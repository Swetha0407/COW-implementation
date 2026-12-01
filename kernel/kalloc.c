
// Physical memory allocator with reference counting for
// Copy-on-Write (COW) page sharing.

#include "types.h"
#include "param.h"
#include "memlayout.h"
#include "spinlock.h"
#include "riscv.h"
#include "defs.h"

void freerange(void *pa_start, void *pa_end);

extern char end[];

struct run {
  struct run *next;
};

// Physical memory starts at KERNBASE.
// One reference-count entry per physical page.
#define NPAGES ((PHYSTOP - KERNBASE) / PGSIZE)

static int page_ref[NPAGES];

struct {
  struct spinlock lock;
  struct run *freelist;
} kmem;

// Convert a physical address into a reference-count array index.
static int
page_index(uint64 pa)
{
  return (pa - KERNBASE) / PGSIZE;
}

void
kinit()
{
  initlock(&kmem.lock, "kmem");
  freerange(end, (void *)PHYSTOP);
}

void
freerange(void *pa_start, void *pa_end)
{
  char *p;

  p = (char *)PGROUNDUP((uint64)pa_start);

  for (; p + PGSIZE <= (char *)pa_end; p += PGSIZE) {
    page_ref[page_index((uint64)p)] = 1;
    kfree(p);
  }
}

// Decrease the reference count.
// Return the page to the free list only when the count reaches zero.
void
kfree(void *pa)
{
  struct run *r;
  uint64 addr = (uint64)pa;

  if ((addr % PGSIZE) != 0 ||
      (char *)pa < end ||
      addr >= PHYSTOP)
    panic("kfree");

  acquire(&kmem.lock);

  int index = page_index(addr);

  if (page_ref[index] < 1)
    panic("kfree ref");

  page_ref[index]--;

  // Another process still uses this physical page.
  if (page_ref[index] > 0) {
    release(&kmem.lock);
    return;
  }

  // No references remain. The page can be reused.
  memset(pa, 1, PGSIZE);

  r = (struct run *)pa;
  r->next = kmem.freelist;
  kmem.freelist = r;

  release(&kmem.lock);
}

// Allocate one physical page.
// A newly allocated page starts with reference count 1.
void *
kalloc(void)
{
  struct run *r;

  acquire(&kmem.lock);

  r = kmem.freelist;

  if (r) {
    kmem.freelist = r->next;
    page_ref[page_index((uint64)r)] = 1;
  }

  release(&kmem.lock);

  if (r)
    memset((char *)r, 5, PGSIZE);

  return (void *)r;
}

// Increase the reference count when a physical page is shared.
void
krefinc(uint64 pa)
{
  if ((pa % PGSIZE) != 0 ||
      pa < (uint64)end ||
      pa >= PHYSTOP)
    panic("krefinc");

  acquire(&kmem.lock);

  int index = page_index(pa);

  if (page_ref[index] < 1)
    panic("krefinc ref");

  page_ref[index]++;

  release(&kmem.lock);
}
