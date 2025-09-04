#include <unistd.h>

void* smalloc(size_t size){
    if(size>0 && size <= 100000000){
        void* ret = sbrk(0);
        int* allocate = static_cast<int*> (sbrk(size));
        if(*allocate != -1){
            return ret;
        }
    }
    return NULL;
}
