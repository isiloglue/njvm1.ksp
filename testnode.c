#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
typedef struct  node
{
    int value;
    struct node* next;
}Node;

Node* create_node(int value){
    Node* neunode=(Node*)malloc(sizeof(Node));
    neunode->value=value;
    neunode->next=NULL;
    return neunode; 
}

Node* append_node(int value, Node* list) {
    if (list == NULL) {
        return create_node(value);
    }

    Node* current = list;
    while (current->next != NULL) {
        current = current->next;
    }

    current->next = create_node(value);
    return list;
}

void free_list(Node* list) {
    Node* temp;
    while (list != NULL) {
        temp = list;
        list = list->next;
        free(temp);
    }
}

int main(void) {
    Node* list = create_node(8);
    printf("Erster Knotenwert: %d\n", list->value);

    list = append_node(12, list);
    printf("Zweiter Knotenwert: %d\n", list->next->value);

    // Speicher freigeben
    free_list(list);

    return 0;
}