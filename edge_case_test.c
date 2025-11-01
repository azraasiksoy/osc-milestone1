#define _GNU_SOURCE
#include "dplist.h"
#include <stdlib.h>
#include <stdio.h>
#include <assert.h>
#include <stdarg.h>

typedef struct {
    	int   id;
	char *name;
} my_element_t;

void *element_copy(void *element){
	my_element_t *src = (my_element_t *)element;
	my_element_t *copy = malloc(sizeof(*copy));
	assert(copy != NULL);
	char *new_name = NULL;
	asprintf(&new_name, "%s", src->name);
	copy->id = src->id;
	copy->name = new_name;
	return (void *)copy;
}

void element_free(void **element){

//frees the string and struct and sets pointer to null

	if(element&& *element){
		my_element_t *p = (my_element_t *)*element;
		free(p->name);
		free(p);
		*element = NULL;
	}
}

int element_compare(void *x, void *y){
	
// compare function to use while searching or an element

	int a = ((my_element_t*)x)-> id;
	int b = ((my_element_t*)y)-> id;
	return (a<b) ? -1:(a>b) ? 1: 0;
}

void ck_assert_msg(bool result, char *msg){
//helper to print error messages

	if (!result){
		printf("%s\n", msg);
	}
}

static my_element_t *mk(int id, const char *name_lit){
//helper to create a simple element fast
	my_element_t *e = malloc(sizeof(*e));
	assert(e);
	e->id = id;
	e->name = (char*)name_lit;
	return e;
}


//Test 1: Checks whether my implementation handles null pointers and
//empty lists safely

static void test_null_and_empty(void) {
    //if list is NULL
    ck_assert_msg(dpl_size(NULL) == -1, "size(NULL) should be -1");
    ck_assert_msg(dpl_get_reference_at_index(NULL, 0) == NULL, "ref(NULL,0) should be NULL");
    ck_assert_msg(dpl_get_element_at_index(NULL, 0) == NULL, "get(NULL,0) should be NULL");
    ck_assert_msg(dpl_get_index_of_element(NULL, NULL) == -1, "index_of(NULL,*) should be -1");


    dplist_t *L = dpl_create(element_copy, element_free, element_compare);
    ck_assert_msg(dpl_size(L) == 0, "size(empty) should be 0");
    ck_assert_msg(dpl_get_reference_at_index(L, 0) == NULL, "ref(empty,0) should be NULL");
    ck_assert_msg(dpl_get_element_at_index(L, 0) == NULL, "get(empty,0) should be NULL");

    //remove on empty list, program should not crash or change anything
    L = dpl_remove_at_index(L, 0, true);
    ck_assert_msg(dpl_size(L) == 0, "size 0 should be kept");
    dpl_free(&L, true);
    ck_assert_msg(L == NULL, "list should be NULL");
}

//Test 2 testing how the list behaves when:
//I insert elements with insert_copy = true
//I insert elements with insert_copy = false
//I remove elements with free_element = true or false

static void test_copy_and_free_flags(void) {
    dplist_t *L = dpl_create(element_copy, element_free, element_compare);

    
    my_element_t *a = mk(1, "a");
    L = dpl_insert_at_index(L, a, 0, true);
    ck_assert_msg(dpl_size(L) == 1, "size should be 1 after insert_copy=true");
    my_element_t *b = mk(2, "b");
    L = dpl_insert_at_index(L, b, 1, false);
    ck_assert_msg(dpl_size(L) == 2, "size should be 2 after insert_copy = false");
    L = dpl_remove_at_index(L, 0, true);
    ck_assert_msg(dpl_size(L) == 1, "size should be 1 after removing head");

    L = dpl_remove_at_index(L, 99, false);
    ck_assert_msg(dpl_size(L) == 0, "size should be 0 after removing last");

    dpl_free(&L, true);
    ck_assert_msg(L == NULL, "list should be NULL after dpl_free");
    free(a);
    free(b);
}

//Test 3:Tests if list correctly clamps indice and if references work correctly.
static void test_clamping_and_reference(void) {
	dplist_t *L = dpl_create(element_copy, element_free, element_compare);

	my_element_t *a = mk(10, "x");
	my_element_t *b = mk(20, "y");
	my_element_t *c = mk(30, "z");
	L = dpl_insert_at_index(L, a, -5, true);  //goes to head
	L = dpl_insert_at_index(L, b,  1, true);  //middle
	L = dpl_insert_at_index(L, c, 99, true);  //clamped to tail
	ck_assert_msg(dpl_size(L) == 3, "size should be 3");
	my_element_t *h = dpl_get_element_at_index(L, -10);
	my_element_t *m = dpl_get_element_at_index(L, 1);
	my_element_t *t = dpl_get_element_at_index(L, 999);
	ck_assert_msg(h && h->id == 10, "index<=0 returns head (id=10)");
	ck_assert_msg(m && m->id == 20, "index=1 returns id=20");
	ck_assert_msg(t && t->id == 30, "big index returns tail (id=30)");

//check that reference & element_at_reference work
	dplist_node_t *ref = dpl_get_reference_at_index(L, 1);
	my_element_t  *me  = dpl_get_element_at_reference(L, ref);
	ck_assert_msg(ref != NULL, "reference at 1 should not be NULL");
	ck_assert_msg(me && me->id == 20, "element at ref idx=1 should be id=20");

	dpl_free(&L, true);
	ck_assert_msg(L == NULL, "list should be NULL after dpl_free");
	free(a); 
	free(b); 
	free(c);
}


int main(void) {
    test_null_and_empty();
    test_copy_and_free_flags();
    test_clamping_and_reference();  
    printf("all tests finished.\n");
    return 0;
}
