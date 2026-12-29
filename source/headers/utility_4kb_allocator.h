//
// Created by rostyan on 03.12.2024.
//

#ifndef DEDOS_PAGE_ALLOCATOR_H
#define DEDOS_PAGE_ALLOCATOR_H
#include "_macroses.h"
#include <stddef.h>

#define COUNT_KERNEL_PTE ALIGN_UP(END_ALLOCATOR_ADDRESS / 4096, 1024)
#define COUNT_KERNEL_PDE COUNT_KERNEL_PTE / 1024

typedef struct {
    void *next_alloc_address;
    void **ptr_free_page;
    void *start_address;
    void *limit_address;
    size_t size_object;
} pagging_allocator;

#pragma pack(push, 1)
typedef struct page_table_entry {
    u32 connecting_page : 1;
    u32 write_mode : 1;
    u32 user_page : 1;
    u32 other_flag : 6;
    u32 avl_bits : 3;
    u32 high_20_bit_address : 20;
} pte;
#pragma pack(pop)

#pragma pack(push, 1)
typedef struct page_directory_entry {
    u32 connecting_page : 1;
    u32 write_mode : 1;
    u32 user_page : 1;
    u32 other_flag : 6;
    u32 avl_bits : 3;
    u32 high_20_bit_address : 20;
} pde;
#pragma pack(pop)

#pragma pack(push, 1)
typedef struct page_directory_entry_large_page {
    u32 connecting_page : 1;      // Бит 0: Present (P)
    u32 write_mode : 1;           // Бит 1: Read/Write (R/W)
    u32 user_page : 1;            // Бит 2: User/Supervisor (U/S)
    u32 pwt : 1;                  // Бит 3: Page-level write-through
    u32 pcd : 1;                  // Бит 4: Page-level cache disable
    u32 accessed : 1;             // Бит 5: Accessed (A)
    u32 dirty : 1;                // Бит 6: Dirty (D)
    u32 page_size : 1;            // Бит 7: Page Size (PS = 1 для 4 МБ)
    u32 global : 1;               // Бит 8: Global (G)
    u32 avl_bits : 3;             // Биты 9–11: Доступны для ОС
    u32 pat : 1;                  // Бит 12: Page Attribute Table
    u32 reserved : 9;             // Биты 13–21: Должны быть 0
    u32 high_10_bit_address : 10; // Биты 22–31: Физический адрес (выровнен на 4 МБ)
} pde_large_page;
#pragma pack(pop)

typedef struct {
    union {
        pte array_pte[1024];
        pde array_pde[1024];
        pde_large_page array_large_page[1024];
    };
} universal_4kb_table;

void pagging_kernel_pte_set_write_mode(size_t index, boolean value);
void pagging_kernel_pte_set_user_mode(size_t index, boolean value);

/// Создает аллокатор для разграничения страниц, внутри аллокатора каждой странце соответсвует 4
/// байта, таким образом он транслирует все 4гб адресного пространства на 4 мб памяти
void pagging_create_allocator_PTE(size_t count_page);
//_________________________________________________________________________________________________
// Методы для работы со страницами, внутри используется аллокатор для разграничения адресного
// пространства

/// Находит свободную страницу, присваевает ей статус аллоцированной и создает page table emtry
/// соответсвующий этой странице с заданными параметрами
pte pagging_alloc_PTE(boolean connecting_page, boolean write_mode, boolean user_page);

/// Аллоцированной странице присваевает статус свободной, исходя из переданного page table emtry
void pagging_free_PTE(pte page_addres);

//_________________________________________________________________________________________________
// Методы для работы с таблицами страниц

/// Выделяет 4кб под page table, зануляет его, создаёт описывающий её поведение page directory emtry
pde pagging_alloc_page_table(boolean connecting_directory, boolean write_directory,
                             boolean user_directory);

/// Освобождает память page table. Всю ответственность за то, что в ней лежало на прогрмаммисте.
/// pde не освобождают выделенные большие страницы

void pagging_free_page_table(pde page_table);
/// Проверяет подключна ли pte с номером index. Если нет, то записывает в неё
/// переданное pte, иначе вызывает kernel panic

void pagging_set_pte_in_page_table(pde page_table, pte new_pte, size_t index);
/// Получает pte c номером index

pte pagging_get_pte_in_page_table(pde page_table, size_t index);
/// Проверяет подключена ли pte с номером index. Если да, то возвращает её, а на её
/// место записывает NULL, иначе вызывает kernell panic
pte pagging_reset_pte_in_page_table(pde page_table, size_t index);

//_________________________________________________________________________________________________
// Методы для работы с таблицами директорий

/// Выделяет 4кб под directory table, зануляет его
universal_4kb_table *pagging_alloc_directory_table();

/// Освобождает память directory table. Всю ответственность за то, что в ней лежало на
/// прогрмаммисте. pde не освобождают выделенные pte
void pagging_free_directory_table(universal_4kb_table *directory_table);

/// Проверяет подключна ли page table с номером index. Если нет, то записывает в неё
/// переданное pde, иначе вызывает kernel panic
void pagging_set_pde_in_directory_table(universal_4kb_table *directory_table, pde new_pde,
                                        size_t index);

/// Получает pde c номером index
pde pagging_get_pde_in_directory_table(universal_4kb_table *directory_table, size_t index);

/// Проверяет подключена ли page table с номером index. Если да, то возвращает её, а на её
/// место записывает NULL, иначе вызывает kernell panic
pde pagging_reset_pde_in_directory_table(universal_4kb_table *directory_table, size_t index);

#endif // DEDOS_PAGE_ALLOCATOR_H
