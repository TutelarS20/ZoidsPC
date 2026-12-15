/* OS threads and message queues (the THP movie player's reader and decoders).

   The GameCube has one CPU: one thread runs at a time, the highest-priority ready one
   (lower number = higher priority; the game's main thread has 16), and another only gets
   the CPU when the running thread blocks (waits on a message, suspends itself, sleeps in
   VIWaitForRetrace) or wakes a thread of higher priority. Here each OS thread is a host
   thread, and a CPU token gives that same exclusion: only the thread holding it runs game
   code, the others wait on their condition variable. The token changes hands at the points
   the GameCube scheduler could switch: in the OS calls below and around the retrace wait.
   A higher-priority thread made ready by an interrupt (the retrace callbacks) gets the CPU
   at the running thread's next OS call instead of at once. Nothing else changes for the
   game: no two of its threads ever run together, as on the hardware, so OSDisableInterrupts
   still has nothing to guard.

   OSCancelThread only ever targets a thread that is not running (the caller has the CPU):
   it is waiting in one of these calls, and leaves the host thread from there. */
#include "types.h"
#include "os_thread.h"
#include "os_message.h"
#include "../include/port_host.h"

enum { ST_READY = 1, ST_RUNNING = 2, ST_WAITING = 4, ST_DEAD = 8 };

typedef struct Rec {
    OSThread *os; /* 0 for the main thread */
    void *(*function)(void *);
    void *argument;
    s32 priority, suspend;
    u32 ready_order; /* FIFO among threads of equal priority */
    u8 state, started, cancelled;
    const void *wait_on; /* the thread queue it waits on (&suspended: its own suspension) */
    void *cond;
    struct Rec *next;
} Rec;

static void *big;       /* guards everything below */
static Rec main_rec;
static Rec *all;        /* every live thread, the main one included */
static Rec *running;    /* holds the CPU token (0: nobody, all are waiting) */
static u32 ready_count;
static s32 other_threads;
static const u8 suspended = 0;
static OSThread main_thread;
static _Thread_local Rec *self;

static void init(void)
{
    if (big)
        return;
    big = port_mutex_new();
    main_rec.priority = 16;
    main_rec.cond = port_cond_new();
    main_rec.state = ST_RUNNING;
    main_rec.started = 1;
    main_rec.next = 0;
    all = &main_rec;
    running = &main_rec;
}

static Rec *me(void) { return self ? self : &main_rec; }

static Rec *best_ready(void)
{
    Rec *best = 0;
    for (Rec *r = all; r; r = r->next)
        if (r->state == ST_READY && !r->cancelled &&
            (!best || r->priority < best->priority ||
             (r->priority == best->priority && (s32)(r->ready_order - best->ready_order) < 0)))
            best = r;
    return best;
}

static void make_ready(Rec *r)
{
    r->state = ST_READY;
    r->wait_on = 0;
    r->ready_order = ++ready_count;
}

/* hand the CPU to the best ready thread (the caller has given it up) */
static void dispatch(void)
{
    running = best_ready();
    if (running) {
        running->state = ST_RUNNING;
        port_cond_signal(running->cond);
    }
}

static void unlink_rec(Rec *r);

/* the end of thread r (with big held): it may hold the CPU only if it finished on its own */
static void finish(Rec *r)
{
    r->state = ST_DEAD;
    if (r->os)
        r->os->state = OS_THREAD_STATE_MORIBUND;
    unlink_rec(r);
    if (running == r)
        dispatch();
    port_mutex_unlock(big);
    port_cond_free(r->cond);
    port_free(r);
}

static void leave(Rec *r) /* a cancelled thread, from its wait, with big held */
{
    finish(r);
    port_thread_exit();
}

/* r is ready: wait until it holds the CPU */
static void wait_for_cpu(Rec *r)
{
    if (!running)
        dispatch();
    while (running != r) {
        if (r->cancelled)
            leave(r);
        port_cond_wait(r->cond, big);
    }
}

/* the running thread r waits (r->wait_on says on what) until woken, then for the CPU */
static void block(Rec *r)
{
    r->state = ST_WAITING;
    dispatch();
    while (r->state == ST_WAITING) {
        if (r->cancelled)
            leave(r);
        port_cond_wait(r->cond, big);
    }
    wait_for_cpu(r);
}

/* the running thread r gives the CPU to a ready thread of higher priority, if there is one */
static void preempt(Rec *r)
{
    Rec *b = best_ready();
    if (b && b->priority < r->priority) {
        make_ready(r);
        dispatch();
        wait_for_cpu(r);
    }
}

static void wake_all(const void *queue)
{
    for (Rec *r = all; r; r = r->next)
        if (r->state == ST_WAITING && r->wait_on == queue) {
            make_ready(r);
            port_cond_signal(r->cond);
        }
}

static void unlink_rec(Rec *r)
{
    for (Rec **p = &all; *p; p = &(*p)->next)
        if (*p == r) {
            *p = r->next;
            break;
        }
    other_threads--;
}

static Rec *find(OSThread *thread)
{
    if (!thread || thread == &main_thread)
        return &main_rec;
    for (Rec *r = all; r; r = r->next)
        if (r->os == thread && !r->cancelled && r->state != ST_DEAD)
            return r;
    return 0;
}

static int entry(void *argument)
{
    Rec *r = (Rec *)argument;
    self = r;
    port_mutex_lock(big);
    wait_for_cpu(r);
    port_mutex_unlock(big);
    void *value = r->function(r->argument);
    r->os->val = value;
    port_mutex_lock(big);
    finish(r);
    return 0;
}

/* ---- threads ------------------------------------------------------------------------------ */
int OSCreateThread(OSThread *thread, void *(*function)(void *), void *argument, void *stack,
                   unsigned long stack_size, long priority, unsigned short attributes)
{
    (void)stack, (void)stack_size;
    if (priority < OS_PRIORITY_MIN || priority > OS_PRIORITY_MAX)
        return 0;
    init();
    Rec *r = (Rec *)port_alloc(sizeof(Rec));
    r->os = thread;
    r->function = function;
    r->argument = argument;
    r->priority = (s32)priority;
    r->suspend = 1;
    r->state = ST_WAITING;
    r->wait_on = &suspended;
    r->cond = port_cond_new();
    thread->state = OS_THREAD_STATE_READY;
    thread->attr = attributes;
    thread->suspend = 1;
    thread->priority = thread->base = (s32)priority;
    thread->val = 0;
    port_mutex_lock(big);
    r->next = all;
    all = r;
    other_threads++;
    port_mutex_unlock(big);
    return 1;
}

long OSResumeThread(OSThread *thread)
{
    init();
    port_mutex_lock(big);
    Rec *r = find(thread);
    long old = r ? r->suspend : 0;
    if (r && r->suspend > 0 && --r->suspend == 0 && r->wait_on == &suspended) {
        make_ready(r);
        if (!r->started) {
            r->started = 1;
            if (!port_thread_start(entry, r, "OSThread"))
                r->state = ST_DEAD;
        } else {
            port_cond_signal(r->cond);
        }
    }
    if (thread)
        thread->suspend = r ? r->suspend : 0;
    preempt(me());
    port_mutex_unlock(big);
    return old;
}

long OSSuspendThread(OSThread *thread)
{
    init();
    port_mutex_lock(big);
    Rec *r = find(thread), *m = me();
    long old = r ? r->suspend++ : 0;
    if (thread)
        thread->suspend = r ? r->suspend : 0;
    if (r == m && r->suspend > 0) {
        r->wait_on = &suspended;
        block(r);
    }
    port_mutex_unlock(big);
    return old;
}

void OSCancelThread(OSThread *thread)
{
    init();
    port_mutex_lock(big);
    Rec *r = find(thread);
    if (r && r != &main_rec && r != me()) {
        r->cancelled = 1;
        thread->state = OS_THREAD_STATE_MORIBUND;
        if (!r->started) {
            r->state = ST_DEAD;
            unlink_rec(r);
            port_cond_free(r->cond);
            port_free(r);
        } else {
            port_cond_signal(r->cond); /* it leaves from its wait */
        }
    }
    port_mutex_unlock(big);
}

void OSExitThread(void *value)
{
    Rec *r = me();
    if (r == &main_rec)
        return;
    r->os->val = value;
    port_mutex_lock(big);
    finish(r);
    port_thread_exit();
}

OSThread *OSGetCurrentThread(void)
{
    Rec *r = me();
    return r->os ? r->os : &main_thread;
}

void OSInitThreadQueue(OSThreadQueue *queue) { queue->head = queue->tail = 0; }

void OSSleepThread(OSThreadQueue *queue)
{
    init();
    port_mutex_lock(big);
    Rec *r = me();
    r->wait_on = queue;
    block(r);
    port_mutex_unlock(big);
}

void OSWakeupThread(OSThreadQueue *queue)
{
    init();
    port_mutex_lock(big);
    wake_all(queue);
    preempt(me());
    port_mutex_unlock(big);
}

void OSYieldThread(void)
{
    init();
    port_mutex_lock(big);
    Rec *r = me(), *b = best_ready();
    if (b && b->priority <= r->priority) {
        make_ready(r);
        dispatch();
        wait_for_cpu(r);
    }
    port_mutex_unlock(big);
}

/* VIWaitForRetrace: the main thread sleeps until the next retrace, and the other threads
   get the CPU meanwhile */
void port_os_cpu_release(void)
{
    if (!other_threads || me() != &main_rec)
        return;
    port_mutex_lock(big);
    main_rec.state = ST_WAITING;
    main_rec.wait_on = &main_rec;
    dispatch();
    port_mutex_unlock(big);
}

void port_os_cpu_acquire(void)
{
    if (!big || me() != &main_rec || main_rec.state == ST_RUNNING)
        return; /* no thread was ever created, or the CPU was not given up */
    port_mutex_lock(big);
    make_ready(&main_rec);
    wait_for_cpu(&main_rec);
    port_mutex_unlock(big);
}

/* ---- message queues ----------------------------------------------------------------------- */
void OSInitMessageQueue(OSMessageQueue *queue, void *messages, long capacity)
{
    OSInitThreadQueue(&queue->queueSend);
    OSInitThreadQueue(&queue->queueReceive);
    queue->msgArray = messages;
    queue->msgCount = capacity;
    queue->firstIndex = 0;
    queue->usedCount = 0;
}

int OSSendMessage(OSMessageQueue *queue, void *message, long flags)
{
    init();
    port_mutex_lock(big);
    Rec *r = me();
    while (queue->usedCount >= queue->msgCount) {
        if (!(flags & 1)) {
            port_mutex_unlock(big);
            return 0;
        }
        r->wait_on = &queue->queueSend;
        block(r);
    }
    ((void **)queue->msgArray)[(queue->firstIndex + queue->usedCount) % queue->msgCount] = message;
    queue->usedCount++;
    wake_all(&queue->queueReceive);
    preempt(r);
    port_mutex_unlock(big);
    return 1;
}

int OSJamMessage(OSMessageQueue *queue, void *message, long flags)
{
    init();
    port_mutex_lock(big);
    Rec *r = me();
    while (queue->usedCount >= queue->msgCount) {
        if (!(flags & 1)) {
            port_mutex_unlock(big);
            return 0;
        }
        r->wait_on = &queue->queueSend;
        block(r);
    }
    queue->firstIndex = (queue->firstIndex + queue->msgCount - 1) % queue->msgCount;
    ((void **)queue->msgArray)[queue->firstIndex] = message;
    queue->usedCount++;
    wake_all(&queue->queueReceive);
    preempt(r);
    port_mutex_unlock(big);
    return 1;
}

int OSReceiveMessage(OSMessageQueue *queue, void *message, long flags)
{
    init();
    port_mutex_lock(big);
    Rec *r = me();
    while (queue->usedCount == 0) {
        if (!(flags & 1)) {
            port_mutex_unlock(big);
            return 0;
        }
        r->wait_on = &queue->queueReceive;
        block(r);
    }
    if (message)
        *(void **)message = ((void **)queue->msgArray)[queue->firstIndex];
    queue->firstIndex = (queue->firstIndex + 1) % queue->msgCount;
    queue->usedCount--;
    wake_all(&queue->queueSend);
    preempt(r);
    port_mutex_unlock(big);
    return 1;
}
