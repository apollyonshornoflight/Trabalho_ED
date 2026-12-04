#include "match.h"
#include <stdlib.h>
#include <string.h>
#include <stdio.h>

struct match{
  int id;
  int time_1;
  int time_2;
  int goals_t1;
  int goals_t2;
} ;

Match *Match_Create(int id_match, int id_team1, int id_team2, int t1_goals, int t2_goals){
  Match *partida = (Match *)malloc(sizeof(Match));
  
  if (partida == NULL){ 
    return NULL; 
  }

  partida->id = id_match;
  partida->time_1 = id_team1;
  partida->time_2 = id_team2;
  partida->goals_t1 = t1_goals;
  partida->goals_t2 = t2_goals;

  return partida;
}

int match_id(Match *m){ return (m == NULL) ? -1 : m->id;}

int id_t1(Match *m){ return (m == NULL) ? -1 : m->time_1;}

int id_t2(Match *m){ return (m == NULL) ? -1 : m->time_2;}

int goals_t1(Match *m){ return (m == NULL) ? -1 : m->goals_t1;}

int goals_t2(Match *m){ return (m == NULL) ? -1 : m->goals_t2;}

void match_free(Match *m){ free(m);}
