#include "utility_4kb_allocator.h"
#include "_macroses.h"
#include "kernel_panic.h"
#include "utility_assert.h"
#include "utility_endless_allocator.h"
#include <stddef.h>

static pagging_allocator g_page_allocator;
static pagging_allocator g_metadata_allocator;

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

/// Создает аллокатор для разграничения страниц, внутри аллокатора каждой странце соответсвует 4
/// байта, таким образом он транслирует все 4гб адресного пространства на 4кб памяти
void pagging_create_allocator_PDE(size_t count_page) {
    pagging_create_allocator(&g_page_allocator, sizeof(void *), count_page);
}

/// Создаёт аллокатор, для размещения 4кб таблиц. Адрес таких таблиц выровнен на 4кб
void pagging_create_allocator_metadata(size_t count_metadata_objects) {
    pagging_create_allocator(&g_metadata_allocator, sizeof(universal_4kb_table),
                             count_metadata_objects);
}

//_________________________________________________________________________________________________
// Методы для работы со страницами, внутри используется аллокатор для разграничения адресного
// пространства

/// Находит свободную большую страницу, присваевает ей статус аллоцированной и создает page
/// directory emtry соответсвующий этой странице с заданными параметрами
pde pagging_alloc_PDE(boolean connecting_page, boolean write_mode, boolean user_page) {
    u32 addres_u32 = (u32)pagging_malloc(&g_page_allocator);
    addres_u32 = (((u32)addres_u32 - (u32)g_page_allocator.start_address) * (1024 * 1024));
    pde new_pde;
    new_pde.connecting_page = connecting_page;
    new_pde.write_mode = write_mode;
    new_pde.user_page = user_page;
    new_pde.pwt = 0;
    new_pde.pcd = 0;
    new_pde.accessed = 0;
    new_pde.dirty = 0;
    new_pde.page_size = 1;
    new_pde.global = 0;
    new_pde.avl_bits = 0b111;
    new_pde.pat = 0;
    new_pde.reserved = 0;
    new_pde.high_10_bit_address = addres_u32 >> 22;
    return new_pde;
}

/// Аллоцированной большой странице присваевает статус свободной, исходя из переданного page
/// directory emtry
void pagging_free_PDE(pde page_addres) {
    void *real_page_address =
        (void *)((((u32)page_addres.high_10_bit_address << 22) & (-1 ^ 0xFFF)) / (1024 * 1024) +
                 (u32)(g_page_allocator.start_address));
    pagging_free(&g_page_allocator, real_page_address);
}

//_________________________________________________________________________________________________
// Методы для работы с таблицами директорий

/// Выделяет 4кб под directory table, зануляет его
universal_4kb_table *pagging_alloc_directory_table() {
    u32 *table = (u32 *)pagging_malloc(&g_metadata_allocator);
    for (int i = 0; i < 1024; i++) {
        table[i] = 0;
    }
    return (universal_4kb_table *)table;
}

/// Освобождает память directory table Всю ответственность за то, что в ней лежало на прогрмаммисте.
/// pde не освобождают выделенные большие страницы
void pagging_free_directory_table(universal_4kb_table *directory_table) {
    pagging_free(&g_metadata_allocator, directory_table);
}

/// Проверяет подключна ли большая страница с номером index. Если нет, то записывает в неё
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
};

/// Проверяет подключена ли большая страница с номером index. Если да, то возвращает её, а на её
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
