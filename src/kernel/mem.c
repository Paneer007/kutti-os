#include "include/kernel/kernel.h"
#include "include/common.h"

extern char __free_ram[], __free_ram_end[];

/* A simple free-list node describing a free run of pages */
struct free_page_run {
    uint32_t   n_pages;       /* number of contiguous free pages in this run */
    struct free_page_run * next;
};

/* Head of free list of page runs */
static struct free_page_run * free_list_head = NULL;

/* Bump pointer for allocations when free list is empty */
static paddr_t next_paddr = (paddr_t) __free_ram;

/* Allocate n pages (4 KB each) */
paddr_t alloc_pages(uint32_t n) {
    struct free_page_run * prev = NULL;
    struct free_page_run * cur  = free_list_head;

    /* Try to find a free run large enough */
    while (cur) {
        if (cur->n_pages >= n) {
            /* Found a suitable run */
            paddr_t addr = (paddr_t) cur;
            if (cur->n_pages == n) {
                /* Exactly fits: remove from list */
                if (prev) {
                    prev->next = cur->next;
                } else {
                    free_list_head = cur->next;
                }
            } else {
                /* Larger run: carve off the front */
                paddr_t ret_addr = addr;
                paddr_t new_run_addr = addr + n * PAGE_SIZE;
                cur->n_pages -= n;
                /* Move the run’s struct to the new location */
                struct free_page_run * new_run = (struct free_page_run *) new_run_addr;
                new_run->n_pages = cur->n_pages;
                new_run->next    = cur->next;
                if (prev) {
                    prev->next = new_run;
                } else {
                    free_list_head = new_run;
                }
                addr = ret_addr;
            }
            /* zero the pages */
            memset((void*) addr, 0, n * PAGE_SIZE);
            return addr;
        }
        prev = cur;
        cur  = cur->next;
    }

    /* Otherwise allocate from bump pointer */
    paddr_t paddr = next_paddr;
    next_paddr += n * PAGE_SIZE;
    if (next_paddr > (paddr_t) __free_ram_end)
        PANIC("out of memory");

    memset((void *) paddr, 0, n * PAGE_SIZE);
    return paddr;
}

/* Free n pages starting at paddr */
void free_pages(paddr_t paddr, uint32_t n) {
    if (!is_aligned(paddr, PAGE_SIZE))
        PANIC("free_pages: unaligned paddr %x", paddr);

    /* Insert the freed run at the head of free list */
    struct free_page_run * node = (struct free_page_run *) paddr;
    node->n_pages = n;
    node->next    = free_list_head;
    free_list_head = node;
    /* Optionally: we could zero the memory or leave it — zeroing helps debug */
    memset((void*) paddr, 0, n * PAGE_SIZE);
}

void map_page(uint32_t *table1, uint32_t vaddr, paddr_t paddr, uint32_t flags) {
    if (!is_aligned(vaddr, PAGE_SIZE))
        PANIC("unaligned vaddr %x", vaddr);

    if (!is_aligned(paddr, PAGE_SIZE))
        PANIC("unaligned paddr %x", paddr);

    uint32_t vpn1 = (vaddr >> 22) & 0x3ff;
    if ((table1[vpn1] & PAGE_V) == 0) {
        uint32_t pt_paddr = alloc_pages(1);
        table1[vpn1] = ((pt_paddr / PAGE_SIZE) << 10) | PAGE_V;
    }

    uint32_t vpn0 = (vaddr >> 12) & 0x3ff;
    uint32_t *table0 = (uint32_t *) ((table1[vpn1] >> 10) * PAGE_SIZE);
    table0[vpn0] = ((paddr / PAGE_SIZE) << 10) | flags | PAGE_V;
}