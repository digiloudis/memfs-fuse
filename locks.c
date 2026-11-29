#include <pthread.h>
#include "locks.h"

// Simple lock interface.
void mutex_init(struct mutex *lock) {
  pthread_mutex_init(&lock->lock, NULL);
}

void mutex_lock(struct mutex *lock) {
  pthread_mutex_lock(&lock->lock);
}

void mutex_unlock(struct mutex *lock) {
  pthread_mutex_unlock(&lock->lock);
}

void mutex_destroy(struct mutex *lock) {
  pthread_mutex_destroy(&lock->lock);
}

// Read-write lock interface.
void rwmutex_init(struct rwmutex *rwlock) {
  pthread_mutex_init(&rwlock->lock, NULL);
  pthread_cond_init(&rwlock->readers_cv, NULL);
  pthread_cond_init(&rwlock->writers_cv, NULL);

  rwlock->readers = 0;
  rwlock->writers = 0;
  rwlock->writing = 0;
}

void rwmutex_read_lock(struct rwmutex *rwlock) {
  pthread_mutex_lock(&rwlock->lock);

  while (rwlock->writing > 0 || rwlock->writers > 0) {
    pthread_cond_wait(&rwlock->readers_cv, &rwlock->lock);
  }

  rwlock->readers++;
  pthread_mutex_unlock(&rwlock->lock);
}

void rwmutex_write_lock(struct rwmutex *rwlock) {
  pthread_mutex_lock(&rwlock->lock);

  rwlock->writers++;
  while (rwlock->writing > 0 || rwlock->readers > 0) {
    pthread_cond_wait(&rwlock->writers_cv, &rwlock->lock);
  }

  rwlock->writers--;
  rwlock->writing = 1;
  pthread_mutex_unlock(&rwlock->lock);
}

void rwmutex_read_unlock(struct rwmutex *rwlock) {
  pthread_mutex_lock(&rwlock->lock);

  rwlock->readers--;
  if (rwlock->readers == 0 && rwlock->writers > 0) {
    pthread_cond_signal(&rwlock->writers_cv);
  }

  pthread_mutex_unlock(&rwlock->lock);
}

void rwmutex_write_unlock(struct rwmutex *rwlock) {
  pthread_mutex_lock(&rwlock->lock);

  rwlock->writing = 0;
  if (rwlock->writers > 0) pthread_cond_signal(&rwlock->writers_cv);
  else pthread_cond_broadcast(&rwlock->readers_cv);

  pthread_mutex_unlock(&rwlock->lock);
}

void rwmutex_destroy(struct rwmutex *rwlock) {
  pthread_mutex_destroy(&rwlock->lock);
  pthread_cond_destroy(&rwlock->readers_cv);
  pthread_cond_destroy(&rwlock->writers_cv);
}
