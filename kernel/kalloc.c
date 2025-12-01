// Physical memory allocator, for user processes,
// kernel stacks, page-table pages,
// and pipe buffers. Allocates whole 4096-byte pages.

#include "types.h"
#include "param.h"
#include "memlayout.h"
#include "spinlock.h"
#include "riscv.h"
#include "defs.h"

void freerange(void *pa_start, void *pa_end);
void freerange_super(void *pa_start, void *pa_end);
void superfree(void *pa);

extern char end[]; // first address after kernel.
                   // defined by kernel.ld.

struct run
{
  struct run *next;
};

struct
{
  struct spinlock lock;
  struct run *freelist;
} kmem;

// [LAB PGTBL] Separate free list for 2MB superpages
struct
{
  struct spinlock lock;
  struct run *freelist;
} kmem_super;

// [LAB PGTBL] Reserve 8 superpages (16MB) at the top of memory
#define NSUPERPAGES 8
// New top for 4KB kalloc pages
#define KENTOP (PHYSTOP - NSUPERPAGES * SUPERPGSIZE)

void kinit()
{
  initlock(&kmem.lock, "kmem");
  initlock(&kmem_super.lock, "kmem_super"); // [LAB PGTBL]

  // [LAB PGTBL] Initialize 4KB pages up to the superpage area
  freerange(end, (void *)KENTOP);
  // [LAB PGTBL] Initialize 2MB superpages
  freerange_super((void *)KENTOP, (void *)PHYSTOP);
}

// vvvv 【已修复】 vvvv
// 这是你之前出错的函数。它必须使用 PGSIZE 和 kfree。
void freerange(void *pa_start, void *pa_end)
{
  char *p;
  p = (char *)PGROUNDUP((uint64)pa_start);
  for (; p + PGSIZE <= (char *)pa_end; p += PGSIZE)
    kfree(p);
}
// ^^^^ 【已修复】 ^^^^

// [LAB PGTBL] Initialize superpage free list
// 这个函数是正确的，它使用 SUPERPGSIZE 和 superfree。
void freerange_super(void *pa_start, void *pa_end)
{
  char *p;
  // Align up to the next 2MB boundary
  p = (char *)SUPERPGROUNDUP((uint64)pa_start);
  for (; p + SUPERPGSIZE <= (char *)pa_end; p += SUPERPGSIZE)
    superfree(p);
}

// Free the page of physical memory pointed at by pa,
// which normally should have been returned by a
// call to kalloc().  (The exception is when
// initializing the allocator; see kinit above.)
void kfree(void *pa)
{
  struct run *r;

  // [LAB PGTBL] Make sure 4KB free is not from superpage area
  if (((uint64)pa % PGSIZE) != 0 || (char *)pa < end || (uint64)pa >= KENTOP)
    panic("kfree");

  // Fill with junk to catch dangling refs.
  memset(pa, 1, PGSIZE);

  r = (struct run *)pa;

  acquire(&kmem.lock);
  r->next = kmem.freelist;
  kmem.freelist = r;
  release(&kmem.lock);
}

// [LAB PGTBL] Free a 2MB superpage
void superfree(void *pa)
{
  struct run *r;

  if (((uint64)pa % SUPERPGSIZE) != 0 || (char *)pa < (char *)KENTOP || (uint64)pa >= PHYSTOP)
    panic("superfree");

  // Fill with junk to catch dangling refs.
  memset(pa, 1, SUPERPGSIZE);

  r = (struct run *)pa;

  acquire(&kmem_super.lock);
  r->next = kmem_super.freelist;
  kmem_super.freelist = r;
  release(&kmem_super.lock);
}

// Allocate one 4096-byte page of physical memory.
// Returns a pointer that the kernel can use.
// Returns 0 if the memory cannot be allocated.
void *
kalloc(void)
{
  struct run *r;

  acquire(&kmem.lock);
  r = kmem.freelist;
  if (r)
    kmem.freelist = r->next;
  release(&kmem.lock);

  if (r)
    memset((char *)r, 5, PGSIZE); // fill with junk
  return (void *)r;
}

// [LAB PGTBL] Allocate one 2MB superpage
void *
superalloc(void)
{
  struct run *r;

  acquire(&kmem_super.lock);
  r = kmem_super.freelist;
  if (r)
    kmem_super.freelist = r->next;
  release(&kmem_super.lock);

  if (r)
    memset((char *)r, 5, SUPERPGSIZE); // fill with junk
  return (void *)r;
}
