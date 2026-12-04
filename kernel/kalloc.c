// Physical memory allocator, for user processes,
// kernel stacks, page-table pages,
// and pipe buffers. Allocates whole 4096-byte pages.
// Cada página lleva un contador de referencias.

#include "types.h"
#include "param.h"
#include "memlayout.h"
#include "spinlock.h"
#include "riscv.h"
#include "defs.h"

#define MAXPAGES (PHYSTOP / PGSIZE)

void _freerange(void *pa_start, void *pa_end);
void _kfree(void *pa);

extern char end[]; // first address after kernel.

struct run {
  struct run *next;
  uint ref; // reference count
};

struct {
  struct spinlock lock;
  struct run *freelist;
  struct run runs[MAXPAGES];
} kmem;

void
kinit()
{
  initlock(&kmem.lock, "kmem");
  _freerange(end, (void *)PHYSTOP);
}

void
_freerange(void *pa_start, void *pa_end)
{
  char *p;
  p = (char *)PGROUNDUP((uint64)pa_start);
  for (; p + PGSIZE <= (char *)pa_end; p += PGSIZE)
    _kfree(p);
}

// Solo durante kinit: mete la página en la lista libre con ref = 0.
void
_kfree(void *pa)
{
  struct run *r;

  if (((uint64)pa % PGSIZE) != 0 || (char *)pa < end || (uint64)pa >= PHYSTOP)
    panic("_kfree");

  memset(pa, 1, PGSIZE);

  r = &kmem.runs[(uint64)pa / PGSIZE];
  r->ref = 0;

  acquire(&kmem.lock);
  r->next = kmem.freelist;
  kmem.freelist = r;
  release(&kmem.lock);
}

// Suelta una referencia; solo con la última vuelve a la lista libre.
void
kfree(void *pa)
{
  struct run *r;
  int last;

  if (((uint64)pa % PGSIZE) != 0 || (char *)pa < end || (uint64)pa >= PHYSTOP)
    panic("kfree");

  r = &kmem.runs[(uint64)pa / PGSIZE];

  acquire(&kmem.lock);
  if (r->ref < 1)
    panic("kfree: ref < 1");
  r->ref--;
  last = (r->ref == 0);
  release(&kmem.lock);

  if (!last)
    return;

  memset(pa, 1, PGSIZE);

  acquire(&kmem.lock);
  r->next = kmem.freelist;
  kmem.freelist = r;
  release(&kmem.lock);
}

// Allocate one 4096-byte page (ref = 1). Returns 0 if out of memory.
void *
kalloc(void)
{
  struct run *r;

  acquire(&kmem.lock);
  r = kmem.freelist;
  if (r) {
    r->ref = 1;
    kmem.freelist = r->next;
  }
  release(&kmem.lock);

  if (r) {
    void *pa = (void *)((r - kmem.runs) * PGSIZE);
    memset(pa, 5, PGSIZE);
    return pa;
  }
  return 0;
}

void
incref(void *pa)
{
  if (((uint64)pa % PGSIZE) != 0 || (char *)pa < end || (uint64)pa >= PHYSTOP)
    panic("incref");

  acquire(&kmem.lock);
  kmem.runs[(uint64)pa / PGSIZE].ref++;
  release(&kmem.lock);
}

uint
getref(void *pa)
{
  uint n;

  if (((uint64)pa % PGSIZE) != 0 || (char *)pa < end || (uint64)pa >= PHYSTOP)
    panic("getref");

  acquire(&kmem.lock);
  n = kmem.runs[(uint64)pa / PGSIZE].ref;
  release(&kmem.lock);
  return n;
}