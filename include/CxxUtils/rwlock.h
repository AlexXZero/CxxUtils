// Since C++17 use std::shared_mutex instead

#ifndef CXX_UTILS_RWLOCK_H
#define CXX_UTILS_RWLOCK_H

#include <pthread.h>

namespace CxxUtils {

class rwlock {
private:
    pthread_rwlock_t _lock;
public:
    rwlock() {
        pthread_rwlock_init(&_lock, nullptr);
    }
    ~rwlock() {
        pthread_rwlock_destroy(&_lock);
    }
    void wrlock() {
        pthread_rwlock_wrlock(&_lock);
    }
    void rdlock() {
        pthread_rwlock_rdlock(&_lock);
    }
    void unlock() {
        pthread_rwlock_unlock(&_lock);
    }
    bool try_rdlock() {
        return pthread_rwlock_tryrdlock(&_lock) == 0;
    }
    bool try_wrlock() {
        return pthread_rwlock_trywrlock(&_lock) == 0;
    }
};

}

#endif /* CXX_UTILS_RWLOCK_H */
