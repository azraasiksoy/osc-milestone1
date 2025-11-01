

#include <stdlib.h>
#include <stdio.h>
#include <assert.h>
#include "dplist.h"




/*
 * The real definition of struct list / struct node
 */

struct dplist_node {
    dplist_node_t *prev, *next;
    void *element;
};

struct dplist {
    dplist_node_t *head;

    void *(*element_copy)(void *src_element);

    void (*element_free)(void **element);

    int (*element_compare)(void *x, void *y);
};


dplist_t *dpl_create(// callback functions
        void *(*element_copy)(void *src_element),
        void (*element_free)(void **element),
        int (*element_compare)(void *x, void *y)
) {
    dplist_t *list;
    list = malloc(sizeof(struct dplist));
    list->head = NULL;
    list->element_copy = element_copy;
    list->element_free = element_free;
    list->element_compare = element_compare;
    return list;
}

void dpl_free(dplist_t **list, bool free_element) {
    
	if (list == NULL || *list == NULL){
		return;
	}
	dplist_node_t *current = (*list) -> head;
	while(current != NULL){
		dplist_node_t *need_to_free = current;
		current = current -> next;//go to the node current points to and
					  //access its" next" field.
		// cannot just free(need_to_free); because we do not know what type of data
		//the pointer returns

		if(free_element && need_to_free-> element !=NULL){
			(*list)-> element_free(&(need_to_free->element));

			//calls the free function. the addr of the node's element is passed 
			//so the function frees the element's memory to avoid 
			//dangling pointers
			
		}

		free(need_to_free);

		//freeign the node struct itself
	}
	free(*list); //doing this in the end so I do not lose access to the whole chain
	*list = NULL; //to prevent this pointer from becoming a dangling pointer
}

dplist_t *dpl_insert_at_index(dplist_t *list, void *element, int index, bool insert_copy) {
	dplist_node_t *ref_at_index, *list_node;
	if (list == NULL) return NULL;

	list_node = malloc(sizeof(dplist_node_t));

	if (list_node==NULL){
		return NULL; ///check memory allocation after malloc  (extra safety)
	}

    //list_node->element = element; now it can be any type of pointer so:


	if(insert_copy){

		if(list->element_copy!=NULL){
	
	//double checking
			list_node-> element= list->element_copy(element); //list has a copy of it

		}

		else{
			//fallback if the copy is not provided but asked for 
			list_node -> element=element;	
		}
	}
	else{
		list_node->element= element; 
		// if insert_copy is false , I do not copy it and store the pointer 
		//directly and I am not responsible for freeing it
	}

    // pointer drawing breakpoint
    if (list->head == NULL) { // covers case 1
        list_node->prev = NULL;
        list_node->next = NULL;
        list->head = list_node;
        // pointer drawing breakpoint
    } else if (index <= 0) { // covers case 2
        list_node->prev = NULL;
        list_node->next = list->head;
        list->head->prev = list_node;
        list->head = list_node;
        // pointer drawing breakpoint
    } else {
        ref_at_index = dpl_get_reference_at_index(list, index);
        assert(ref_at_index != NULL);
        // pointer drawing breakpoint
        if (index < dpl_size(list)) { // covers case 4
            list_node->prev = ref_at_index->prev;
            list_node->next = ref_at_index;
            ref_at_index->prev->next = list_node;
            ref_at_index->prev = list_node;
            // pointer drawing breakpoint
        } else { // covers case 3
            assert(ref_at_index->next == NULL);
            list_node->next = NULL;
            list_node->prev = ref_at_index;
            ref_at_index->next = list_node;
            // pointer drawing breakpoint
        }
    }
    return list;

}

dplist_t *dpl_remove_at_index(dplist_t *list, int index, bool free_element) {

	if (list == NULL){
		return NULL;
	}

	if( list->head == NULL){
		return list;
	}
    	
	dplist_node_t *reference = dpl_get_reference_at_index(list, index); 
	
	if(reference == NULL){
		return list;
	}//extra safety check here - I do not know if it is that necessary in my case 
	//but maybe useful for the tests
	
	//if the reference has a previous node,  the removed node is either in the
	//middle or in the end. so the previous node's next pointer should skip
	//reference and point to the next node after the reference 

	if(reference -> prev != NULL){
		reference -> prev -> next = reference -> next;
	}

	else{
	// if not a previous node, then I am at the head
	// then the new head should be the node after the previous head of the list
		list-> head = reference -> next; 
	}


	if(reference -> next != NULL){
	// if the node in questio has another node ahead, it is not the last node
	// then the next node's prev  after the reference should point to the node before
	// the reference 
		reference->next-> prev = reference -> prev; 
	}

	// free(reference); For the milestone ex, I  need to also check free_element
	//to free the element the node pointer is pointing to

	if(free_element && reference-> element !=NULL ){
		if(list -> element_free !=NULL){
			list->element_free(&(reference->element)); 
	//again, if free_element is true, I also free the data inside the node since
	//the list does not know what type of data it is, element_free is called 
		}
	
	} 

	//now freeing the node itself
	free(reference);
	return list;
}



int dpl_size(dplist_t *list) {

	if(list == NULL){
		return -1;
	}
	
	int count = 0;

	dplist_node_t *current = list -> head;

	while( current != NULL){ // run until I reach the end of the list
		count++;
		current = current->next;
		
	}
   	 return count;

//did not change anything since the size does not depend on the type of element
}

void *dpl_get_element_at_index(dplist_t *list, int index) {
        if(list ==NULL || list-> head == NULL){
                return NULL;//return type is changed from ex1
        }
        // if index<= 0, this will give the first node and if index isn too large then 
        //the last node
        dplist_node_t *reference = dpl_get_reference_at_index(list, index);

        //again extra safety check although if the list and head is valid the 
        //reference cannot be possibly null

        if(reference == NULL){
                return NULL; //again the return type is changed from the first element
                        //to null
        }

        return reference -> element;



}

int dpl_get_index_of_element(dplist_t *list, void *element) {

	if (list == NULL || list->head == NULL){
		return -1;
	}

	int index = 0;

	dplist_node_t *current = list->head;

	while(current != NULL){
		//check if it is the same element we want per node
		if(list->element_compare != NULL){

			//change from ex1 since again, I do not know the type of 
			//pointer
			if(list->element_compare(current->element,element)==0){
				return index;
			}
		}

		else{
				
		//fallback if no comparator is provided
			if(current->element==element){
				return index;
			}
		}
		current = current->next;
		index++;
	}

    	return -1;

}

dplist_node_t *dpl_get_reference_at_index(dplist_t *list, int index) {
	

//no changes needed from the ex1 version since the logic does not care about the data
//type and works with only nodes anyways
    	int count = 0;
	if( list == NULL||list->head == NULL){ // if pointer null
		return NULL;
	}                                     //if list empty
		

	dplist_node_t *current = list->head;

	if(index <= 0){
		return current;
	} // if the index is smaller or equal to zero, return the first node

	// if not, walk through the list but stop when it ends and if the index is
	//too big just return the last node

	
	while(current->next != NULL && count < index){
		current = current -> next;
		count++;
	}

	// here current is either the node at the given index or the last node 
	return current;

}

void *dpl_get_element_at_reference(dplist_t *list, dplist_node_t *reference) {
	if(list==NULL || list->head == NULL||reference == NULL ){
 //check for null  or empty list or null reference pointer		
		return NULL;
	}
//iterate over the list node by node, so that we see the given reference 
//pointer actually exists inside this list

	for (dplist_node_t *current = list->head; current != NULL; current = current->next) {
        	if (current == reference) {
			return current->element;
		}
	}
    	return NULL;
}

