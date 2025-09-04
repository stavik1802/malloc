//
// Created by stavo on 10/08/2024.
//

#include <unistd.h>
#include <cstring>
#include <iostream>
using namespace std;


struct MallocMetadata {
    size_t size;
    bool is_free;
    MallocMetadata* next;
    MallocMetadata* prev;
};

MallocMetadata* list_of_blocks;
int num_allocated_blocks=0;
int total_allocated_bytes=0;
int num_free_blocks=0;
int total_free_bytess=0;
int list_size=0;


void set_alone(MallocMetadata* item){
    item->next =NULL;
    item->prev =NULL;
}

void set_first(MallocMetadata* item){
    item->next = list_of_blocks;
    list_of_blocks->prev=item;
    item->prev=NULL;
}

void set_last(MallocMetadata* item, MallocMetadata* it){
    item->next = NULL;
    it->next= item;
    item->prev= it;
}

void set_between(MallocMetadata* item, MallocMetadata* it){
    MallocMetadata* temp = it->next;
    item->next = temp;
    it->next= item;
    item->prev = it;
    temp->prev=item;
}

MallocMetadata* add_new(MallocMetadata* item){
    ++list_size;
    if(list_of_blocks == NULL){
        set_alone(item);
        return item;
    }
    if (item < list_of_blocks){
        set_first(item);
        return item;
    }
    for(MallocMetadata* it = list_of_blocks; it != NULL; it=it->next){
        if(it<item && it->next==NULL){
            set_last(item, it);
            return list_of_blocks;
        }
        if(it<item && item < it->next){
            set_between(item, it);
            return list_of_blocks;
        }
    }
    return NULL;
}

void* smalloc(size_t size){
    if(size>0 && size <= 100000000){
        for(MallocMetadata* it = list_of_blocks; it != NULL; it = it->next){
            if(it->is_free && it->size >= size){
                it->is_free = false;
                ++num_allocated_blocks;
                --num_free_blocks;
                total_allocated_bytes+=it->size;
                total_free_bytess-=it->size;
                return (void*)(it + 1);
            }
        }
        void* ret = sbrk(0);
        int* allocate = static_cast<int*> (sbrk(size+ sizeof(MallocMetadata)));
        if(*allocate != -1){
            MallocMetadata* temp = (MallocMetadata*)ret;
            temp->size=size;
            temp->is_free=false;
            list_of_blocks = add_new(temp);
            ++num_allocated_blocks;
            total_allocated_bytes += size;
            return (void*)((MallocMetadata*)(ret) + 1);
        }
    }
    return NULL;
}

void* scalloc(size_t num, size_t size){
    int real_size = num*size;
    void* ret = smalloc(real_size);
    if (ret != NULL){
        return memset(ret, 0 , real_size);
    }
    return NULL;
}

void sfree(void* p){
    if (p != NULL){
        MallocMetadata* temp = (MallocMetadata*)p-1;
        temp->is_free = true;
        int size = temp->size;
        total_free_bytess+=size;
        ++num_free_blocks;
        total_allocated_bytes -= size;
        --num_allocated_blocks;
    }
}

void* srealloc(void* oldp, size_t size){
    if(size>0 && size <= 100000000){
        if (oldp != NULL){
            MallocMetadata* temp = (MallocMetadata*)oldp -1;
            if (size <= temp->size){
                return  oldp;
            }
            void* ret = smalloc(size);
            if(ret == NULL)
                return NULL;
            std::memmove(ret, oldp, size);
            sfree(oldp);
            return ret;
        }
        else{
            return smalloc(size);
        }
    }
    return NULL;
}

size_t _num_free_blocks(){
    return num_free_blocks;
}
size_t _num_free_bytes(){
    return total_free_bytess;
}

size_t _num_allocated_blocks(){
    return num_allocated_blocks + num_free_blocks;
}

size_t _num_allocated_bytes(){
    return total_free_bytess + total_allocated_bytes;
}

size_t _num_meta_data_bytes(){
    return sizeof(MallocMetadata) * list_size;
}

size_t _size_meta_data(){
    return sizeof(MallocMetadata);
}