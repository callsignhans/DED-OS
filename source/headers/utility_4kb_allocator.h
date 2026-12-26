//
// Created by rostyan on 03.12.2024.
//

#ifndef DEDOS_PAGE_ALLOCATOR_H
#define DEDOS_PAGE_ALLOCATOR_H
#include "_macroses.h"
#include <stddef.h>

typedef struct {
    void *next_alloc_address;
    void **ptr_free_page;
    void *start_address;
    void *limit_address;
    size_t size_object;
} pagging_allocator;

#pragma pack(push, 1)
typedef struct page_directory_entry {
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
} pde;
#pragma pack(pop)

typedef struct {
    pde array_pde[1024];
} universal_4kb_table;

/// Создает аллокатор для разграничения страниц, внутри аллокатора каждой странце соответсвует 4
/// байта, таким образом он транслирует все 4гб адресного пространства на 4кб памяти
void pagging_create_allocator_PDE(size_t count_page);

/// Создаёт аллокатор, для размещения 4кб таблиц. Адрес таких таблиц выровнен на 4кб
void pagging_create_allocator_metadata(size_t count_metadata_objects);

//_________________________________________________________________________________________________
// Методы для работы со страницами, внутри используется аллокатор для разграничения адресного
// пространства

/// Находит свободную большую страницу, присваевает ей статус аллоцированной и создает page
/// directory emtry соответсвующий этой странице с заданными параметрами
pde pagging_alloc_PDE(boolean connecting_page, boolean write_mode, boolean user_page);

/// Аллоцированной большой странице присваевает статус свободной, исходя из переданного page
/// directory emtry
void pagging_free_PDE(pde page_addres);

//_________________________________________________________________________________________________
// Методы для работы с таблицами директорий

/// Выделяет 4кб под directory table, зануляет его
universal_4kb_table *pagging_alloc_directory_table();

/// Освобождает память directory table Всю ответственность за то, что в ней лежало на прогрмаммисте.
/// pde не освобождают выделенные большие страницы
void pagging_free_directory_table(universal_4kb_table *directory_table);

/// Проверяет подключна ли большая страница с номером index. Если нет, то записывает в неё
/// переданное pde, иначе вызывает kernel panic
void pagging_set_pde_in_directory_table(universal_4kb_table *directory_table, pde new_pde,
                                        size_t index);

/// Получает pde c номером index
pde pagging_get_pde_in_directory_table(universal_4kb_table *directory_table, size_t index);

/// Проверяет подключена ли большая страница с номером index. Если да, то возвращает её, а на её
/// место записывает NULL, иначе вызывает kernell panic
pde pagging_reset_pde_in_directory_table(universal_4kb_table *directory_table, size_t index);

#endif // DEDOS_PAGE_ALLOCATOR_H
