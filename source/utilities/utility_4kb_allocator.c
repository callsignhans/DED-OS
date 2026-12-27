#include "utility_4kb_allocator.h"
#include "_macroses.h"
#include "kernel_panic.h"
#include "utility_assert.h"
#include "utility_endless_allocator.h"
#include <stddef.h>

#define COUNT_KERNEL_PTE ALIGN_UP(END_ALLOCATOR_ADDRESS / 4096, 1024)
#define COUNT_KERNEL_PDE COUNT_KERNEL_PTE / 1024

static pagging_allocator g_page_allocator;
static pagging_allocator g_metadata_allocator;
static pte kernel_pte[COUNT_KERNEL_PTE];
static pde kernel_pde[COUNT_KERNEL_PDE];

static void pagging_create_allocator(pagging_allocator *allocator, size_t size_object,
                                     size_t count_page) {
    allocator->size_object = size_object;
    allocator->ptr_free_page = NULL;
    allocator->start_address = endless_calloc(count_page, size_object, size_object);
    allocator->next_alloc_address = allocator->start_address;
    allocator->limit_address = allocator->start_address + (count_page * size_object);
};

static void *pagging_malloc(pagging_allocator *allocator) {
    ASSERT(allocator->start_address != NULL, "global_pagging_allocator->is not initialized");
    void *answer = NULL;
    if (allocator->limit_address > allocator->next_alloc_address) {
        answer = allocator->next_alloc_address;
        allocator->next_alloc_address = allocator->next_alloc_address + allocator->size_object;
    } else if (allocator->ptr_free_page != NULL) {
        answer = allocator->ptr_free_page;
        allocator->ptr_free_page = *allocator->ptr_free_page;
    }
    if (answer == NULL) {
        kernel_panic("full memory used, cannot malloc page memory");
    }
    return answer;
}

static void pagging_free(pagging_allocator *allocator, void *address) {
    // 1. Проверка попадания в границы пула
    if (address >= allocator->limit_address || address < allocator->start_address) {
        kernel_panic("Address %x doesn't belong address space [%x, %x]", (u32)address,
                     (u32)allocator->start_address, (u32)allocator->limit_address);
    }
    // 2. Проверка, что адрес ещё не был выделен (находится в неиспользованной зоне)
    if (address >= allocator->next_alloc_address) {
        kernel_panic("Freeing unallocated address %x", (u32)address);
    }
    // 3. Проверка кратности адреса размеру объекта (защита от сдвинутых указателей)
    u32 offset = (byte *)address - (byte *)allocator->start_address;
    if (offset % allocator->size_object != 0) {
        kernel_panic("Unaligned free address %x", (u32)address);
    }
    // 4. Проверка на Double Free (поиск адреса в списке уже освобождённых блоков)
    void **curr = allocator->ptr_free_page;
    while (curr != NULL) {
        if ((void *)curr == address) {
            kernel_panic("Double free detected at address %x", (u32)address);
        }
        curr = (void **)(*curr);
    }

    *(void **)address = allocator->ptr_free_page;
    allocator->ptr_free_page = (void **)address;
}

static void *paging_alloc_4kb() {
    u32 address_u32 = (u32)pagging_malloc(&g_page_allocator);
    universal_4kb_table *table =
        (universal_4kb_table *)(((u32)address_u32 - (u32)g_page_allocator.start_address) * (1024));
    return (void *)table;
}

void pagging_kernel_pte_set_write_mode(size_t index, boolean value) {
    if (kernel_pte[0].avl_bits == 0b111) {
        if (index > COUNT_KERNEL_PTE) {
            kernel_panic("Invalid index %d for kernel PTE, max is %d", index, COUNT_KERNEL_PTE);
        }
        kernel_pte[index].write_mode = value;
        pagging_reset_pte_in_page_table(kernel_pde[index / 1024], index % 1024);
        pagging_set_pte_in_page_table(kernel_pde[index / 1024], kernel_pte[index], index % 1024);
    } else {
        kernel_panic("Invalid kernel PTE state, expected 0b111, got %d", kernel_pte[0].avl_bits);
    }
}

void pagging_kernel_pte_set_user_mode(size_t index, boolean value) {
    if (kernel_pte[0].avl_bits == 0b111) {
        if (index > COUNT_KERNEL_PTE) {
            kernel_panic("Invalid index %d for kernel PTE, max is %d", index, COUNT_KERNEL_PTE);
        }
        kernel_pte[index].user_page = value;
        pagging_reset_pte_in_page_table(kernel_pde[index / 1024], index % 1024);
        pagging_set_pte_in_page_table(kernel_pde[index / 1024], kernel_pte[index], index % 1024);
    } else {
        kernel_panic("Invalid kernel PTE state, expected 0b111, got %d", kernel_pte[0].avl_bits);
    }
}

/// Создает аллокатор для разграничения страниц, внутри аллокатора каждой странце соответсвует 4
/// байта, таким образом он транслирует все 4гб адресного пространства на 4 мб памяти
void pagging_create_allocator_PTE(size_t count_page) {
    pagging_create_allocator(&g_page_allocator, sizeof(void *), count_page);
    if (kernel_pte[0].avl_bits != 0b111) {
        for (size_t i = 0; i < COUNT_KERNEL_PTE; i++) {
            kernel_pte[i] = pagging_alloc_PTE(TRUE, TRUE, FALSE);
        }
        for (size_t i = 0; i < COUNT_KERNEL_PDE; i++) {
            kernel_pde[i] = pagging_alloc_page_table(TRUE, TRUE, FALSE);
            for (size_t j = 0; j < 1024; j++) {
                pagging_set_pte_in_page_table(kernel_pde[i], kernel_pte[i * 1024 + j], j);
            }
        }
    }
}

//_________________________________________________________________________________________________
// Методы для работы со страницами, внутри используется аллокатор для разграничения адресного
// пространства

/// Находит свободную страницу, присваевает ей статус аллоцированной и создает page table emtry
/// соответсвующий этой странице с заданными параметрами
pte pagging_alloc_PTE(boolean connecting_page, boolean write_mode, boolean user_page) {
    u32 address_u32 = (u32)paging_alloc_4kb();
    pte new_pte = (pte){0};
    new_pte.connecting_page = connecting_page;
    new_pte.write_mode = write_mode;
    new_pte.user_page = user_page;
    new_pte.avl_bits = 0b111;
    new_pte.high_20_bit_address = address_u32 >> 12;
    return new_pte;
}

/// Аллоцированной странице присваевает статус свободной, исходя из переданного page table emtry
void pagging_free_PTE(pte page_addres) {
    void *real_page_address = (void *)(((u32)page_addres.high_20_bit_address << 2) +
                                       (u32)(g_page_allocator.start_address));
    pagging_free(&g_page_allocator, real_page_address);
}

//_________________________________________________________________________________________________
// Методы для работы с таблицами страниц

/// Выделяет 4кб под page table, зануляет его, создаёт описывающий её поведение page directory emtry
pde pagging_alloc_page_table(boolean connecting_directory, boolean write_directory,
                             boolean user_directory) {
    universal_4kb_table *table = paging_alloc_4kb();
    for (size_t i = 0; i < 1024; i++) {
        table->array_pte[i] = (pte){0};
    }
    pde new_pde = {0}; // сбрасывает other_flag (включая бит PS) в 0
    new_pde.connecting_page = connecting_directory;
    new_pde.write_mode = write_directory;
    new_pde.user_page = user_directory;
    new_pde.avl_bits = 0b111;
    new_pde.high_20_bit_address = (u32)table >> 12; // адрес выровнен на 4 КБ, младшие 12 бит == 0
    return new_pde;
}

/// Освобождает память page table. Всю ответственность за то, что в ней лежало на прогрмаммисте.
/// pde не освобождают выделенные большие страницы
void pagging_free_page_table(pde page_table) {
    void *real_page_address = (void *)(((u32)page_table.high_20_bit_address << 2) +
                                       (u32)(g_page_allocator.start_address));
    pagging_free(&g_page_allocator, real_page_address);
}

/// Проверяет подключна ли pte с номером index. Если нет, то записывает в неё
/// переданное pte, иначе вызывает kernel panic
void pagging_set_pte_in_page_table(pde page_table, pte new_pte, size_t index) {
    ASSERT(index < 1024, "Page table index out of bounds");
    universal_4kb_table *table = (universal_4kb_table *)((u32)page_table.high_20_bit_address << 12);
    ASSERT(table != NULL, "Page table pointer is NULL");

    if (table->array_pte[index].connecting_page == 0) {
        table->array_pte[index] = new_pte;
    } else {
        kernel_panic("Page table entry at index %zu is already occupied", index);
    }
}

/// Получает pte c номером index
pte pagging_get_pte_in_page_table(pde page_table, size_t index) {
    ASSERT(index < 1024, "Page table index out of bounds");
    universal_4kb_table *table = (universal_4kb_table *)((u32)page_table.high_20_bit_address << 12);
    ASSERT(table != NULL, "Page table pointer is NULL");

    return table->array_pte[index];
}

/// Проверяет подключена ли pte с номером index. Если да, то возвращает её, а на её
/// место записывает NULL, иначе вызывает kernell panic
pte pagging_reset_pte_in_page_table(pde page_table, size_t index) {
    ASSERT(index < 1024, "Page table index out of bounds");
    universal_4kb_table *table = (universal_4kb_table *)((u32)page_table.high_20_bit_address << 12);
    ASSERT(table != NULL, "Page table pointer is NULL");

    if (table->array_pte[index].connecting_page != 0) {
        pte old_pte = table->array_pte[index];
        table->array_pte[index] = (pte){0};
        return old_pte;
    } else {
        kernel_panic("Page table entry at index %zu is not allocated", index);
        return (pte){0};
    }
}

//_________________________________________________________________________________________________
// Методы для работы с таблицами директорийн

/// Выделяет 4кб под directory table, зануляет его. Сразу транслирует свой 4 килобачтный участок
/// памяти на виртуальный адрес 0xFF800000 (4гб - 8мб). Если массив pte ядра пуст, то сразу
/// выделяем для него все необходимые pde и pte
universal_4kb_table *pagging_alloc_directory_table() {
    universal_4kb_table *table = paging_alloc_4kb();
    table->array_pde[0] = kernel_pde[0];
    for (size_t i = 1; i < 1024; i++) {
        table->array_pde[i] = (pde){0};
    }
    return (universal_4kb_table *)table;
}

/// Освобождает память directory table. Всю ответственность за то, что в ней лежало на
/// прогрмаммисте. pde не освобождают выделенные pte
void pagging_free_directory_table(universal_4kb_table *directory_table) {
    void *real_page_address =
        (void *)(((u32)directory_table >> 12) + (u32)(g_page_allocator.start_address));
    pagging_free(&g_page_allocator, real_page_address);
}

/// Проверяет подключна ли page table с номером index. Если нет, то записывает в неё
/// переданное pde, иначе вызывает kernel panic
void pagging_set_pde_in_directory_table(universal_4kb_table *directory_table, pde new_pde,
                                        size_t index) {
    ASSERT(directory_table != NULL, "directory_table is NULL");
    ASSERT(index < 1024, "Page directory index out of bounds");
    if (directory_table->array_pde[index].connecting_page == 0) {
        directory_table->array_pde[index] = new_pde;
    } else {
        kernel_panic("Page directory entry at index %zu is already occupied", index);
    }
}

/// Получает pde c номером index
pde pagging_get_pde_in_directory_table(universal_4kb_table *directory_table, size_t index) {
    ASSERT(directory_table != NULL, "directory_table is NULL");
    ASSERT(index < 1024, "Page directory index out of bounds");
    return directory_table->array_pde[index];
}

/// Проверяет подключена ли page table с номером index. Если да, то возвращает её, а на её
/// место записывает NULL, иначе вызывает kernell panic
pde pagging_reset_pde_in_directory_table(universal_4kb_table *directory_table, size_t index) {
    ASSERT(directory_table != NULL, "directory_table is NULL");
    ASSERT(index < 1024, "Page directory index out of bounds");
    if (directory_table->array_pde[index].connecting_page != 0) {
        pde old_pde = directory_table->array_pde[index];
        directory_table->array_pde[index] = (pde){0};
        return old_pde;
    } else {
        kernel_panic("Page directory entry at index %zu is not allocated", index);
        return (pde){0};
    }
}
