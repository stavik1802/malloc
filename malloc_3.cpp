#include <unistd.h>
#include <sys/mman.h>
#include <stdlib.h>
#include <cmath>
#include <cstring>
#include <iostream>
#define MAX_ORDER 10
#define MAX_SIZE 131072
#define MAX_ALLOC 100000000
//------------------------------- data structures for program-------------------------------
struct MallocMetadata {
    size_t size;
    MallocMetadata* next;
    MallocMetadata* prev;
};
size_t _size_meta_data(){
    return sizeof(MallocMetadata);
}

bool allocatedFlag=false;
int countAllocatedBlocks = 0, sumAllocatedBytes = 0;
MallocMetadata* blockListArr[11] = {NULL,NULL,NULL,NULL,NULL,NULL,NULL,NULL,NULL,NULL,NULL};
//-------------------------------helpers for management--------------------------------------


void set_alone(MallocMetadata* item){
    item->next =NULL;
    item->prev =NULL;
}

void set_first(MallocMetadata* item,MallocMetadata* list){
    item->next = list;
    list->prev=item;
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

MallocMetadata* add_new(MallocMetadata* list, MallocMetadata* item){

    if(list == NULL){
        set_alone(item);
        return item;
    }
    if(item < list){
        set_first(item,list);
        return item;
    }
    for(MallocMetadata* it = list; it != NULL; it = it->next){
        if(it < item && it->next == NULL){
            set_last(item,it);
            break;
        }
        if(it < item && item < it->next){
            set_between(item,it);
            break;
        }
    }
    return list;
}

void initializer() {//need to adjust it a little bit more
    void *block = sbrk(0);
    unsigned long long align = 32 * MAX_SIZE - (unsigned long long) (block) % (32 * MAX_SIZE);
    block = sbrk(align);
    block = sbrk(32 * MAX_SIZE);
    if (block != (void *) -1) {
        for (int i = 0; i < 32; ++i) {
            MallocMetadata *temp = (MallocMetadata *) ((char *) block + i * MAX_SIZE);
            temp->size = MAX_SIZE - _size_meta_data();
            blockListArr[MAX_ORDER] = add_new(blockListArr[MAX_ORDER], temp);
        }
    }
}

MallocMetadata* remove(MallocMetadata* list, MallocMetadata* element){
    if(list != element){
        for(MallocMetadata* it = list; it != NULL; it = it->next){
            if(it == element){
                if(it->prev){
                    it->prev->next=it->next;
                }
                if(it->next){
                    it->next->prev=it->prev;
                }
                break;
            }
        }
        return list;
    }
    else {
        MallocMetadata *temp = list->next;
        if (temp) temp->prev = NULL;
        return temp;
    }
}

int find_what_arr(MallocMetadata* element){
    for(int i=0;i<=MAX_ORDER;++i){
        MallocMetadata* temp = blockListArr[i];
        while(temp!=NULL){
            if(temp==element)
                return i;
            temp=temp->next;
        }
    }
    return -1;
}

MallocMetadata* Uniting_blocks(MallocMetadata* block, int order, int orderLimit){
    if(order < orderLimit){
        MallocMetadata* buddy = (MallocMetadata*)((unsigned long long)(block) ^ (block->size+_size_meta_data()));
        if(find_what_arr(buddy)>=order) {
            blockListArr[order] = remove(blockListArr[order], block);
            blockListArr[order] = remove(blockListArr[order], buddy);
            block->size += buddy->size + _size_meta_data();
            buddy->size = block->size;
            MallocMetadata *newBlock = (block < buddy) ? block : buddy;
            blockListArr[order + 1] = add_new(blockListArr[order + 1], newBlock);
            return Uniting_blocks(newBlock, order + 1, orderLimit);
        }
    }
    return block;
}

int get_the_order(size_t size){
    unsigned temp_size = 128;
    size_t size_meta_data = _size_meta_data();
    for(unsigned i=0;i<MAX_ORDER;++i){
         if(size+size_meta_data<=temp_size){
             return i;
         }
        temp_size*=2;
    }
    return MAX_ORDER;
}

bool can_do_merge(MallocMetadata* block, int sizeNeeded){
    int size = block->size + _size_meta_data();
    int size_needed = get_the_order(sizeNeeded);
    for(int i = get_the_order(block->size); i < size_needed; ++i){
        MallocMetadata* buddy = (MallocMetadata*)((unsigned long long)(block) ^ size);
        if(find_what_arr(buddy) == -1) return false;
        block = (block < buddy) ? block : buddy;
        size *= 2;
    }
    return true;
}
void fragment(int order){
    MallocMetadata* temp = blockListArr[order];
    blockListArr[order] = remove(blockListArr[order], temp);
    int size_metadata = _size_meta_data();
    temp->size = ((temp->size + size_metadata) / 2) - size_metadata;
    MallocMetadata* buddy = (MallocMetadata*)((char*)temp + temp->size + size_metadata);
    buddy->size = temp->size;
    blockListArr[order-1] = add_new(blockListArr[order-1], temp);
    blockListArr[order-1] = add_new(blockListArr[order-1], buddy);
}

//int find_free_block(int order){
//    if(order>MAX_ORDER)
//        return -1;
//    MallocMetadata* temp=blockListArr[order];
//    if(temp!=NULL)
//        return order;
//    return find_free_block(order+1);
//}

int find_free_block(int order){
    for(int i = order; i<=MAX_ORDER && i>=0; ++i){
        MallocMetadata* temp=blockListArr[i];
        if(temp!=NULL)
            return i;
    }
    return -1;
}

//-----------------------------------large allocations helpers--------------------------------------------
void* allocate_with_mmap(size_t size){
    MallocMetadata* address = (MallocMetadata*)mmap(NULL,size + _size_meta_data(),PROT_READ|PROT_WRITE,MAP_PRIVATE|MAP_ANONYMOUS,-1,0);
    if(address==MAP_FAILED)
        return NULL;
    ++countAllocatedBlocks;
    address->size = size;
    sumAllocatedBytes+=size;
    return (void*)(address + 1);
}
void free_with_munmap(void* p){
    MallocMetadata* temp = (MallocMetadata*)p - 1;
    sumAllocatedBytes -= temp->size;
    --countAllocatedBlocks;
    munmap(temp, temp->size + _size_meta_data());
}
///--------------------------------library functions----------------------------------------------------
void* smalloc(size_t size){
    if(!allocatedFlag){
        allocatedFlag=true;
        initializer();
    }
    if(size > 0 && size <= MAX_ALLOC){
        if(size + _size_meta_data() > MAX_SIZE) return allocate_with_mmap(size);
        int order = get_the_order(size);
        int freeOrder = find_free_block(order);
        if(freeOrder>=0){
            while(freeOrder>order){
                fragment(freeOrder);
                freeOrder--;
            }
            MallocMetadata* temp = blockListArr[order];
            blockListArr[order]=remove(blockListArr[order],temp);
            sumAllocatedBytes += temp->size;
            ++countAllocatedBlocks;
            return (void*)(temp+1);
        }
    }
    return NULL;
}

void sfree(void* p){
    if(p == NULL)
        return;
    MallocMetadata* temp=(MallocMetadata*)p - 1;
    int temp_size = temp->size;
    if(find_what_arr(temp)<0){
        if(temp_size + _size_meta_data() > MAX_SIZE){
            free_with_munmap(p);
        }
        else {
            int order = get_the_order(temp_size);
            blockListArr[order] = add_new(blockListArr[order], temp);
            sumAllocatedBytes -= temp_size;
            --countAllocatedBlocks;
            Uniting_blocks(temp, order, MAX_ORDER);
        }
    }

}

void* scalloc(size_t num, size_t size){
    void* temp = smalloc(num * size);
    if(temp == NULL) return NULL;
    return std::memset(temp, 0, num * size);
}

void* srealloc(void* oldp, size_t size){
    if(size > 0) {
        if(oldp){
            MallocMetadata* temp = (MallocMetadata*)oldp - 1;
            if(temp->size + _size_meta_data() > MAX_SIZE){
                void* res = smalloc(size);
                if(res){
                    std::memmove(res, oldp, temp->size);
                    sfree(oldp);
                    return res;
                }
                return oldp;
            }
            else if(size <= temp->size){
                return oldp;
            }
            else if(can_do_merge(temp, size)){
                int oldSize = temp->size;
                MallocMetadata* res = Uniting_blocks(temp, get_the_order(temp->size), get_the_order(size));
                std::memmove((void*)(res + 1), oldp, oldSize);
                int order = get_the_order(res->size);
                blockListArr[order] = remove(blockListArr[order], res);
                sumAllocatedBytes += res->size - oldSize;

                return (void*)(res + 1);
            }
            else {
                void *res = smalloc(size);
                if (res) {
                    std::memmove(res, oldp, temp->size);
                    sfree(oldp);
                    return res;
                }
            }
        }
        else {
            return smalloc(size);
        }
    }
    return NULL;
}

size_t _num_free_blocks(){
    size_t count = 0;
    for(int i = 0; i <= MAX_ORDER; i++){
        for(MallocMetadata* it = blockListArr[i]; it!= NULL; it = it->next){
            count++;
        }
    }
    return count;
}
/*size_t _num_free_bytes(){
    size_t count = 0;
    int counter =0;
    int total_free_blocks=0;
    for(int i = 0; i <= MAX_ORDER; i++){
        for(MallocMetadata* it = blockListArr[i]; it!= NULL; it = it->next){
            //count += it->size;
            counter++;
            total_free_blocks++;
        }
       // std::cout <<"this is iter"<<i<<"this is counter"<<counter<<std::endl;
        count += 128 * pow(2,i) *counter;
        counter =0;
    }
    std::cout <<"this is total free blocks "<<total_free_blocks<<std::endl;
    std::cout <<"size of meta data "<<_size_meta_data() <<std::endl;
    std::cout <<"count "<<count <<std::endl;
    return (count- _size_meta_data()*total_free_blocks);
}*/

size_t _num_free_bytes(){
    size_t count = 0;
    for(int i = 0; i <= MAX_ORDER; i++){
        for(MallocMetadata* it = blockListArr[i]; it!= NULL; it = it->next){
            count += it->size;
        }
    }
    return count;
}
size_t _num_allocated_blocks(){
    return countAllocatedBlocks + _num_free_blocks();
}
size_t _num_allocated_bytes(){
    return sumAllocatedBytes + _num_free_bytes();
}
size_t _num_meta_data_bytes(){
    return _size_meta_data() * _num_allocated_blocks();
}

