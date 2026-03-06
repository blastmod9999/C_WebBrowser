//Nica Antonio-Ionut 313CA
#include <stdlib.h>
#include <stdio.h>
#include <string.h>

typedef struct linked_list_t linked_list_t;
typedef struct tab tab;
typedef struct page page;
typedef struct tabsList tabsList;
typedef struct browser browser;

struct page {
	int id;
	char url[50];
	char *description;
};

typedef struct dll_node_t {
	tab *tab;
	struct dll_node_t *next, *prev;
} dll_node_t;

typedef struct ll_node_t {
	page *page;
	struct ll_node_t *next;
} ll_node_t;

struct linked_list_t {
	ll_node_t *head;
	int data_size;
	int size;
};

struct f_b_stack {
	struct linked_list_t *list;
};

struct tab {
	int id;
	struct page *current_page;
	struct f_b_stack *backwardstack;
	struct f_b_stack *forwardstack;
};

struct tabsList {
	dll_node_t *sentinel;
	int size;
	int data_size;
	int next_tab_id;
};

struct browser {
	tab *current;
	tabsList list;
};

//Functie pentru eliberarea din memorie a unei stive
void stack_free(struct f_b_stack *stack)
{
	if (!stack)
		return;

	ll_node_t *current = stack->list->head;
	while (current) {
		ll_node_t *temp = current;
		current = current->next;
		free(temp);
	}
	free(stack->list);
	free(stack);
}

//Functie pt eliberarea memoriei alocate pt lista de taburi
void free_list(tabsList *list)
{
	if (!list)
		return;

	dll_node_t *current = list->sentinel->next;
	while (current != list->sentinel) {
		dll_node_t *temp = current;
		current = current->next;
		// Stergem din fiecare tab forward/backward stack
		if (temp->tab->backwardstack) {
			stack_free(temp->tab->backwardstack);
		}
		if (temp->tab->forwardstack) {
			stack_free(temp->tab->forwardstack);
		}

		free(temp->tab);
		free(temp);
	}

	free(list->sentinel);
}

///////Functie pentru crearea linked list specifica stivei forward/back...
linked_list_t *ll_create(int data_size)
{
	linked_list_t *list = malloc(sizeof(linked_list_t));
	if (!list) {
		printf("malloc failed\n");
		return NULL;
	}
	list->head = NULL;
	list->data_size = data_size;
	list->size = 0;
	return list;
}

///Functie specifica pt crearea listei de taburi (lista dublu inlantuita)
void dll_create(tabsList *list, int data_size)
{
	list->data_size = data_size;
	list->size = 0;

	//Initializare santinela ca un nod normal(setata cu NULL)
	list->sentinel = malloc(sizeof(dll_node_t));
	if (!list->sentinel) {
		printf("malloc failed\n");
		return;
	}
	//Santinela nu tine tab si pointeaza la inceput catrea ea insasi
	list->sentinel->tab = NULL;
	list->sentinel->next = list->sentinel;
	list->sentinel->prev = list->sentinel;
}

//Aceasta functie adauga NEW_TAB in lista de taburi
void add_tab(tabsList *list, tab *new_tab, browser *b)
{
	//Alocam memorie pt un nou nod
	dll_node_t *new_node = malloc(sizeof(dll_node_t));
	if (!new_node) {
		printf("malloc failed\n");
		return;
	}

	new_node->tab = new_tab;

	//Fiind o lista dublu inlantuita si circulara adaugam in
	//spatele santinelei noul nod astfel cand parcurgem va fi
	//cel mai nou adaugat
	dll_node_t *last = list->sentinel->prev;

	last->next = new_node;
	new_node->prev = last;
	new_node->next = list->sentinel;
	list->sentinel->prev = new_node;
	b->current = new_node->tab;
	list->size++;
}

void PRINT(browser *b, FILE *output)
{

	dll_node_t *current = b->list.sentinel->next;

	//Gasim tabul curent
	while (current != b->list.sentinel) {
		if (current->tab == b->current) {
			break;
		}
		current = current->next;
	}

	//Afisam de la tabul curent inainte
	dll_node_t *start = current->next;
	while (start != current) {
		//Sarim Santinela
		if (start == b->list.sentinel) {
			start = start->next;
			continue;
		}
		fprintf(output, "%d ", start->tab->id);
		start = start->next;
	}

	fprintf(output, "\n");
}

//Functie care creeaza taburile pe care le adauga add_tab
void create_tab(tabsList *list, int id, browser *b, page *pagini)
{
	tab *new_tab = malloc(sizeof(tab));
	if (!new_tab) {
		printf("malloc failed\n");
		return;
	}
	//La inceput fiecare tab primeste pagina default
	new_tab->current_page = &pagini[0];
	//Tabului ii se atribuie id ul incrementat fata de cel anterior
	new_tab->id = id;
	//Pt fiecare tab nou se aloca stiva backward
	new_tab->backwardstack = malloc(sizeof(struct f_b_stack));
	if (!new_tab->backwardstack) {
		printf("malloc failed\n");
		free(new_tab);
		return;
	}
	new_tab->backwardstack->list = ll_create(sizeof(page));
	//idem pt forward si se verifica alocarea
	new_tab->forwardstack = malloc(sizeof(struct f_b_stack));
	if (!new_tab->forwardstack) {
		printf("malloc failed\n");
		stack_free(new_tab->backwardstack);
		free(new_tab);
		return;
	}
	new_tab->forwardstack->list = ll_create(sizeof(page));
	if (!new_tab->forwardstack->list) {
		printf("malloc failed\n");
		stack_free(new_tab->forwardstack);
		stack_free(new_tab->backwardstack);
		free(new_tab);
		return;
	}
	//Dupa ce suntem siguri ca fiecare tab este alocat corect
	//Acesta este trimis la functia care il adauga in lista de taburi
	add_tab(list, new_tab, b);
}

//Functie pt inchiderea unui tab si eliberarea lui
void CLOSE(browser *b)
{
	//Se ia tabul current din browser si se cauta
	//In lista de taburi pana il gasim
	tab *current = b->current;
	dll_node_t *temp = b->list.sentinel->next;
	while (temp != b->list.sentinel) {
		if (temp->tab == current) {
			break;
		}
		temp = temp->next;
	}
	//luam 2 pointeri pentru urmatorul si
	//si prev tab
	dll_node_t *prev = temp->prev;
	dll_node_t *next = temp->next;

	//scoatem legaturile de la tabul pe care
	//vrem sa il eliminam si il ocolim
	prev->next = next;
	next->prev = prev;

	//Stergem stivele forward si backward din tab
	if (temp->tab->backwardstack) {
		stack_free(temp->tab->backwardstack);
		temp->tab->backwardstack = NULL;
	}
	if (temp->tab->forwardstack) {
		stack_free(temp->tab->forwardstack);
		temp->tab->forwardstack = NULL;
	}
	//stergem tabul din nod si il eliberam
	free(temp->tab);
	temp->tab = NULL;
	free(temp);

	b->list.size--;
	//setam tabul curent pe cel din urma sa
	if (prev != b->list.sentinel) {
		b->current = prev->tab;
	} else {
		b->current = b->list.sentinel->prev->tab;
	}
}

//Functie pt deschiderea tabului in browser
int OPEN(browser *b, int id, FILE *output)
{
	dll_node_t *temp = b->list.sentinel->next;
	//Cautam tabul pe care vrem sa il deschidem
	//si il setam ca tabul curent
	while (temp != b->list.sentinel) {
		if (temp->tab->id == id) {
			b->current = temp->tab;
			return 0;
		}
		temp = temp->next;
	}
	//Daca nu exista return -1 si eroare
	//-1 ne ajuta la PRINT_HISTORY pt a verifica daca
	//tabul respectiv exista.
	fprintf(output, "403 Forbidden\n");
	return -1;
}

//Functie pt avansarea in lista de taburi
void NEXT(browser *b)
{
	dll_node_t *temp = b->list.sentinel->next;
	//Cautam in lista tabul curent.
	while (temp->tab != b->current) {
		temp = temp->next;
	}
	//Verificam sa nu fie santinela urmatorul tab si
	//il setam pe next ca fiind cel curent
	if (temp->next == b->list.sentinel) {
		b->current = b->list.sentinel->next->tab;
	} else {
		b->current = temp->next->tab;
	}
}

//idem prev tab
void PREV(browser *b)
{
	dll_node_t *temp = b->list.sentinel->next;
	while (temp->tab != b->current) {
		temp = temp->next;
	}
	//Verificam ca cel din urma sa nu fie santinela
	//daca este o sarim idem next tab
	if (temp->prev == b->list.sentinel) {
		b->current = b->list.sentinel->prev->tab;
	} else {
		b->current = temp->prev->tab;
	}
}

//Functie pt deschiderea unei pagini
void PAGE(browser *b, int id, page *pagini, FILE *output)
{
	if (id < 0 || id > 50) {
		fprintf(output, "403 Forbidden\n");
		return;
	}

	//dam assign corect la id ul paginii pt
	//a corespunde cu id ul din array
	for (int i = 0; i < 50; i++) {
		if (pagini[i].id == id) {
			id = i;
			break;
		}
	}
	//Stergem stiva forward si o realocam cand deschidem o noua pagina
	if (b->current->forwardstack) {
		stack_free(b->current->forwardstack);
		b->current->forwardstack = malloc(sizeof(struct f_b_stack));
		if (!b->current->forwardstack) {
			printf("malloc failed\n");
			stack_free(b->current->backwardstack);
			free(b->current);
			return;
		}
		b->current->forwardstack->list = ll_create(sizeof(page));
		if (!b->current->forwardstack->list) {
			printf("malloc failed\n");
			stack_free(b->current->forwardstack);
			stack_free(b->current->backwardstack);
			free(b->current);
			return;
		}
	}

	//Salvam pagina curenta in stiva backward
	ll_node_t *new_node = malloc(sizeof(ll_node_t));
	if (!new_node) {
		printf("malloc failed\n");
		return;
	}
	new_node->page = b->current->current_page;
	new_node->next = b->current->backwardstack->list->head;
	b->current->backwardstack->list->head = new_node;
	b->current->backwardstack->list->size++;

	//Pagina curenta devine cea nou deschisa
	b->current->current_page = &pagini[id];
}

//Functie pt afisearea tuturor url urilor paginilor deschise
//din tabul curent (il deschidem in main)
void PRINT_HISTORY(browser *b, FILE *output)
{
	//Daca nu are nici o stiva afisam direct url ul paginii deschise
	//adica default
	if (!b->current->backwardstack || !b->current->forwardstack) {
		fprintf(output, "%s", b->current->current_page->url);
		return;
	}

	//Afisam intai forward dupa url ul paginii deschise apoi back
	ll_node_t *current1 = b->current->forwardstack->list->head;
	while (current1) {
		fprintf(output, "%s", current1->page->url);
		current1 = current1->next;
	}
	fprintf(output, "%s", b->current->current_page->url);
	ll_node_t *current = b->current->backwardstack->list->head;
	while (current) {
		fprintf(output, "%s", current->page->url);
		current = current->next;
	}
}

void BACKWARD(browser *b, FILE *output)
{
	//Verificam sa nu fie stiva goala
	if (!b->current->backwardstack || !b->current->backwardstack->list->head) {
		fprintf(output, "403 Forbidden\n");
		return;
	}
	// Bagam pe pag. curenta in stiva forward
	ll_node_t *forward = malloc(sizeof(ll_node_t));
	if (!forward) {
		printf("malloc failed\n");
		return;
	}
	forward->page = b->current->current_page;
	forward->next = b->current->forwardstack->list->head;
	b->current->forwardstack->list->head = forward;
	b->current->forwardstack->list->size++;
	//Scoatem ultima pagina din stiva
	ll_node_t *backward = b->current->backwardstack->list->head;
	b->current->backwardstack->list->head = backward->next;
	//o facem apoi pagina curenta si eliberam memoria
	b->current->current_page = backward->page;
	free(backward);
	b->current->backwardstack->list->size--;
}

void FORWARD(browser *b, FILE *output)
{
	//Verificam sa nu fie stiva goala
	if (!b->current->forwardstack || !b->current->forwardstack->list->head) {
		fprintf(output, "403 Forbidden\n");
		return;
	}

	// Bagam pe pag. curenta in stiva back
	ll_node_t *backward = malloc(sizeof(ll_node_t));
	if (!backward) {
		printf("malloc failed\n");
		return;
	}
	backward->page = b->current->current_page;
	backward->next = b->current->backwardstack->list->head;
	b->current->backwardstack->list->head = backward;
	b->current->backwardstack->list->size++;

	//Scoatem ultima pagina din stiva
	ll_node_t *forward = b->current->forwardstack->list->head;
	b->current->forwardstack->list->head = forward->next;

	//o facem apoi pagina curenta si eliberam memoria
	b->current->current_page = forward->page;
	free(forward);
	b->current->forwardstack->list->size--;
}

int main(void)
{
	int id_page, id_tab = 0, n_pages = 0, n_operation = 0;
	char *operation, *url, *description;
	page pagini[50];

	//Se dau valorile default pt pagina default. (id 0)
	pagini[0].id = 0;
	strcpy(pagini[0].url, "https://acs.pub.ro/\n");
	pagini[0].description = malloc(18 * sizeof(char));
	strcpy(pagini[0].description, "Computer Science\n");

	//Alocarea browserului
	browser *b = malloc(sizeof(browser));
	if (!b) {
		printf("malloc failed\n");
		return 1;
	}
	//Se creaza lista dublu inlantuita cu santinela
	//din browser
	dll_create(&b->list, sizeof(tab));
	//Se creeaza primul tab cu ID 0
	create_tab(&b->list, 0, b, pagini);

	url = malloc(50 * sizeof(char));
	description = malloc(100 * sizeof(char));
	if (!url)
		printf("malloc failed url");

	//Deschiderea si verificarea fisierelor de intrare/iesire
	FILE *input = fopen("tema1.in", "r");
	if (!input) {
		printf("no input file\n");
		return 1;
	}

	FILE *output = fopen("tema1.out", "w");
	if (!output) {
		printf("no output file\n");
		fclose(input);
		return 1;
	}
	fscanf(input, "%d", &n_pages);
	//Citirea tuturor paginilor si alocarea memoriei
	//pentru descrierea fiecareia
	for (int i = 1; i <= n_pages; i++) {
		fscanf(input, "%d ", &id_page);
		fgets(url, 50, input);
		fgets(description, 100, input);

		pagini[i].id = id_page;
		strcpy(pagini[i].url, url);
		//Se aloca memorie pentru descriere exact cat este nevoie.
		pagini[i].description = malloc((strlen(description) + 1) * sizeof(char));
		strcpy(pagini[i].description, description);
	}

	//Interpretatea comenzilor si trimiterea lor catre functiile
	//Corespunzatoare
	fscanf(input, "%d ", &n_operation);
	operation = malloc(20 * sizeof(char));

	for (int i = 0; i < n_operation; i++) {
		fscanf(input, "%s", operation);
		if (strcmp(operation, "NEW_TAB") == 0) {
			create_tab(&b->list, ++id_tab, b, pagini);
		} else if (strcmp(operation, "PRINT") == 0) {
			fprintf(output, "%d ", b->current->id);
			PRINT(b, output);
			fprintf(output, "%s\n", b->current->current_page->description);
		} else if (strcmp(operation, "CLOSE") == 0) {
			if (b->list.size == 1) {
				fprintf(output, "403 Forbidden\n");
				continue;
			}
			CLOSE(b);
		} else if (strcmp(operation, "OPEN") == 0) {
			int id_temp;
			if (b->list.size == 1) {
				fprintf(output, "403 Forbidden\n");
				fscanf(input, "%d ", &id_temp);
				continue;
			}
			fscanf(input, "%d ", &id_temp);
			OPEN(b, id_temp, output);
		} else if (strcmp(operation, "NEXT") == 0) {
			if (b->list.size == 1)
				continue;
			NEXT(b);
		} else if (strcmp(operation, "PREV") == 0) {
			if (b->list.size == 1)
				continue;
			PREV(b);
		} else if (strcmp(operation, "PAGE") == 0) {
			int id_temp, ok = 0, j;
			fscanf(input, "%d ", &id_temp);
			for (j = 0; j <= n_pages; j++) {
				if (pagini[j].id == id_temp)
					ok = 1;
			}
			if (n_pages == 0 || ok == 0) {
				fprintf(output, "403 Forbidden\n");
				continue;
			}
			PAGE(b, id_temp, pagini, output);
		} else if (strcmp(operation, "PRINT_HISTORY") == 0) {
			int id_temp;
			fscanf(input, "%d ", &id_temp);
			//Aici verificam daca tabul exista si il deschidem
			if (OPEN(b, id_temp, output) == -1)
				continue;
			PRINT_HISTORY(b, output);
		} else if (strcmp(operation, "BACKWARD") == 0) {
			BACKWARD(b, output);
		} else if (strcmp(operation, "FORWARD") == 0) {
			FORWARD(b, output);
		}
	}
	//FREE - ZONE
	//Eliberarea descrierii din toate paginile citite
	for (int i = 0; i <= n_pages; i++) {
		if (pagini[i].description) {
			free(pagini[i].description);
			pagini[i].description = NULL;
		}
	}

	//Eliberarea tuturor elementelor inclusiv
	//lista de taburi
	free_list(&b->list);
	free(url);
	free(description);
	free(operation);
	free(b);
	//inchiderea fisierelor
	fclose(input);
	fclose(output);

	return 0;
}
