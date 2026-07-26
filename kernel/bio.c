#include "types.h"
#include "param.h"
#include "spinlock.h"
#include "sleeplock.h"
#include "riscv.h"
#include "defs.h"
#include "fs.h"
#include "buf.h"

#define NBUCKET 13

struct {
  struct spinlock lock;
  struct buf buf[NBUF];
} bcache;

struct bucket {
  struct spinlock lock;
  struct buf head;
};

struct bucket bcache_bucket[NBUCKET];
struct spinlock bcache_eviction_lock;

static int
hash(uint dev, uint blockno)
{
  return (dev ^ blockno) % NBUCKET;
}

void
binit(void)
{
  struct buf *b;

  initlock(&bcache.lock, "bcache");

  for (int i = 0; i < NBUCKET; i++) {
    char name[16];
    snprintf(name, sizeof(name), "bcache.bucket_%d", i);
    initlock(&bcache_bucket[i].lock, name);
    bcache_bucket[i].head.prev = &bcache_bucket[i].head;
    bcache_bucket[i].head.next = &bcache_bucket[i].head;
  }
  initlock(&bcache_eviction_lock, "bcache.eviction");

  for (b = bcache.buf; b < bcache.buf + NBUF; b++) {
    initsleeplock(&b->lock, "buffer");
    b->refcnt = 0;
    b->valid = 0;
    b->bucket = 0;
    b->dev = 0;
    b->blockno = 0;
    b->lastuse = 0;
    b->next = bcache_bucket[0].head.next;
    b->prev = &bcache_bucket[0].head;
    bcache_bucket[0].head.next->prev = b;
    bcache_bucket[0].head.next = b;
  }
}

static struct buf*
bget(uint dev, uint blockno)
{
  struct buf *b;
  int bucket = hash(dev, blockno);


  /*
   * 第一次查找
   */
  acquire(&bcache_bucket[bucket].lock);

  for(b = bcache_bucket[bucket].head.next;
      b != &bcache_bucket[bucket].head;
      b = b->next){

    if(b->dev == dev && b->blockno == blockno){

      b->refcnt++;

      release(&bcache_bucket[bucket].lock);

      acquiresleep(&b->lock);

      return b;
    }
  }

  release(&bcache_bucket[bucket].lock);



  /*
   * miss，需要分配新的buffer
   * 这里串行化，保证唯一性
   */
  acquire(&bcache_eviction_lock);



  /*
   * 第二次检查
   *
   * 防止两个CPU同时miss同一个block
   */
  acquire(&bcache_bucket[bucket].lock);


  for(b = bcache_bucket[bucket].head.next;
      b != &bcache_bucket[bucket].head;
      b = b->next){

    if(b->dev == dev && b->blockno == blockno){

      b->refcnt++;

      release(&bcache_bucket[bucket].lock);

      release(&bcache_eviction_lock);


      acquiresleep(&b->lock);

      return b;
    }
  }


  release(&bcache_bucket[bucket].lock);



  /*
   * 寻找LRU victim
   */
  struct buf *victim = 0;
  uint oldest = ~0U;


  for(int i=0;i<NBUCKET;i++){

    acquire(&bcache_bucket[i].lock);


    for(b = bcache_bucket[i].head.next;
        b != &bcache_bucket[i].head;
        b = b->next){


      if(b->refcnt == 0 &&
         b->lastuse < oldest){

        oldest = b->lastuse;
        victim = b;
      }

    }


    release(&bcache_bucket[i].lock);
  }



  if(victim == 0){

    release(&bcache_eviction_lock);

    panic("bget: no buffers");
  }



  /*
   * 从旧bucket删除
   */
  int old_bucket = victim->bucket;


  acquire(&bcache_bucket[old_bucket].lock);


  if(victim->refcnt != 0){

    release(&bcache_bucket[old_bucket].lock);
    release(&bcache_eviction_lock);

    panic("bget: victim busy");
  }


  victim->prev->next = victim->next;
  victim->next->prev = victim->prev;


  release(&bcache_bucket[old_bucket].lock);



  /*
   * 加入新的bucket
   */
  acquire(&bcache_bucket[bucket].lock);


  victim->dev = dev;
  victim->blockno = blockno;
  victim->valid = 0;
  victim->refcnt = 1;
  victim->lastuse = ticks;
  victim->bucket = bucket;


  victim->next = bcache_bucket[bucket].head.next;
  victim->prev = &bcache_bucket[bucket].head;


  bcache_bucket[bucket].head.next->prev = victim;
  bcache_bucket[bucket].head.next = victim;


  release(&bcache_bucket[bucket].lock);



  release(&bcache_eviction_lock);



  acquiresleep(&victim->lock);


  return victim;
}

struct buf*
bread(uint dev, uint blockno)
{
  struct buf *b;

  b = bget(dev, blockno);
  if(!b->valid) {
    virtio_disk_rw(b, 0);
    b->valid = 1;
  }
  return b;
}

void
bwrite(struct buf *b)
{
  if(!holdingsleep(&b->lock))
    panic("bwrite");
  virtio_disk_rw(b, 1);
}

void
brelse(struct buf *b)
{
  if (!holdingsleep(&b->lock))
    panic("brelse");

  releasesleep(&b->lock);

  int bucket = b->bucket;
  acquire(&bcache_bucket[bucket].lock);
  if (b->refcnt <= 0) {
    panic("brelse: refcnt <= 0");
  }
  b->refcnt--;
  if (b->refcnt == 0) {
    b->lastuse = ticks;
  }
  release(&bcache_bucket[bucket].lock);
}

void
bpin(struct buf *b) {
  int bucket = b->bucket;
  acquire(&bcache_bucket[bucket].lock);
  b->refcnt++;
  release(&bcache_bucket[bucket].lock);
}

void
bunpin(struct buf *b) {
  int bucket = b->bucket;
  acquire(&bcache_bucket[bucket].lock);
  b->refcnt--;
  release(&bcache_bucket[bucket].lock);
}
