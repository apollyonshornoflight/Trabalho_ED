#ifndef MATCHLIST_H
#define MATCHLIST_H
#include "match.h"

typedef struct matchnode MatchNode;
typedef struct matchlist MatchList;

// cria a lista encadeada
MatchList *ml_create();

// checa se tá vazio, se sim, retorna 1, senão retorna 0
int ml_is_empty(MatchList *ml);

// libera a memória da lista
void ml_free(MatchList *ml); 

// insere match dentro de matchlist
void ml_insert(MatchList *ml, Match *m);

// retorna match;
Match *ml_find_match(MatchList *ml, int id);

// retorna um ponteiro pro primeiro nó da lista de partidas
MatchNode *ml_first(MatchList *ml);

// retorna um ponteiro pro próximo nó de um node
MatchNode *ml_next(MatchNode *n);

// retorna um ponteiro para a partida correspondente de um nó
Match *ml_node_match(MatchNode *n);

#endif
