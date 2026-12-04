#include <stdio.h>
#include <string.h>
#include "team.h"
#include "teamlist.h"
#include "match.h"
#include "matchlist.h"
#include "league.h"

#define NAME_WIDTH 15

// Conta quantos caracteres (e não bytes) a string tem. Em UTF-8, um caractere pode usar
// vários bytes (o "õ" usa 2), e os bytes extras começam com os bits 10xxxxxx: ignoramos
// esses bytes na contagem. Precisamos disso porque o printf alinha colunas contando bytes,
// então sem este ajuste a tabela desalinha nos nomes com acento.
static int utf8_len(const char *s)
{
    int n = 0;
    for (; *s != '\0'; s++)
        if (((unsigned char)*s & 0xC0) != 0x80)
            n++;
    return n;
}

int main(void) {
    // carga: lê os arquivos times.csv e partidas.csv, guardando seus dados em memória.
    // area dedicada aos arquivos de times
    
    // abre times.csv para leitura
    FILE *teams_file = fopen("times.csv", "r");
    
    // se não conseguir abrir o arquivo, avisa qual arquivo falhou e encerra com erro
    if (teams_file == NULL){
        printf("erro ao abrir times.csv\n");
        return 1; 
    }
    
    // lista com os times
    TeamList *team_list = tl_create();
    // se não conseguir criar a lista, avisa e encerra com erro, fechando antes o arquivo aberto
    if (team_list == NULL) {
        printf("falha ao criar lista de times\n");
        fclose(teams_file);
        return 1;
    }
    fscanf(teams_file, "%*[^\n]\n"); //pra descartar a primeira linha
    
    // variaveis que vão receber os dados do arquivo
    int read_team_id;
    char read_team_name[50];

    // lê id e nome de cada linha e para quando não conseguir ler os 2 campos (fim do arquivo).
    // O espaço no início do formato pula quebras de linha e linhas em branco. O nome vai até a
    // vírgula ou o fim da linha (%49[^,\r\n]): aceita acentos e espaços e também arquivos com
    // final de linha do Windows (\r\n). O limite de 49 caracteres deixa espaço para o '\0'
    // no vetor de 50.
    while (fscanf(teams_file, " %d , %49[^,\r\n]", &read_team_id, read_team_name) == 2){
        //cria o time
        Team *team = team_create(read_team_id, read_team_name);
        // se não conseguir criar o time, avisa e encerra com erro, liberando antes a lista
        // de times (com os times já inseridos) e fechando o arquivo
        if (team == NULL) {
            printf("falha na criação da variavel time\n");
            tl_free(team_list);
            fclose(teams_file);
            return 1;
        }
        // adiciona o time criado no teamlist
        tl_append(team_list, team);
    }
    // fecha o arquivo
    fclose(teams_file);

    //area dedicada aos arquivos das partidas
    // abre partidas.csv para leitura
    FILE *matches_file = fopen("partidas.csv", "r");
    
    // se não conseguir abrir o arquivo, avisa qual falhou e encerra com erro,
    // liberando antes a lista de times
    if (matches_file == NULL){
        printf("erro ao abrir partidas.csv\n");
        tl_free(team_list);
        return 1;
    }

    // lista com as partidas
    MatchList *match_list = ml_create();
    // se não conseguir criar a lista de partidas, avisa e encerra com erro,
    // liberando a lista de times e fechando o arquivo
    if (match_list == NULL) {
        printf("falha ao criar lista de partidas\n");
        tl_free(team_list);
        fclose(matches_file);
        return 1;
    }
    
    // variáveis que recebem os 5 campos de cada linha de partidas.csv: id da partida,
    // ids dos dois times e gols de cada time
    int read_match_id, read_team1_id, read_team2_id, read_team1_goals, read_team2_goals;
    
    // pula a primeira linha
    fscanf(matches_file, "%*[^\n]\n");
    // lê os 5 campos de cada partida e continua enquanto conseguir ler todos
    // (o espaço no início do formato pula quebras de linha e linhas em branco)
    while (fscanf(matches_file, " %d , %d , %d , %d , %d", &read_match_id, &read_team1_id, &read_team2_id, &read_team1_goals, &read_team2_goals) == 5){
        // criar match
        Match *match = Match_Create(read_match_id, read_team1_id, read_team2_id, read_team1_goals, read_team2_goals);
        // se não conseguir criar a partida, avisa e encerra com erro, liberando as listas
        // e fechando o arquivo
        if (match == NULL) {
            printf("falha na criação de match\n");
            ml_free(match_list);
            tl_free(team_list);
            fclose(matches_file);
            return 1;
        }
        // insere na matchlist
        ml_insert(match_list, match);
    }
    // fecha o arquivo
    fclose(matches_file);

    //Apuração: percorre as partidas e, para cada uma, atualiza as estatísticas dos dois times envolvidos.
    // atualiza V, E, D, GM e GS dos dois times de cada partida (partidas com id de time
    // inexistente são ignoradas e reportadas no stderr)
    league_update_data(match_list, team_list);

    //Classificação: ordena os times conforme os critérios da Seção 2.4.
    // league_ordered_list devolve uma lista nova, já ordenada, e libera a lista original
    // (team_list). A partir daqui só ordered_list é válida, e ela é dona dos times: por
    // isso só ela é liberada no final do programa.
    TeamList *ordered_list = league_ordered_list(team_list);
    // se a ordenação falhar, avisa e encerra com erro, liberando a lista de partidas
    if (ordered_list == NULL) {
        printf("falha ao ordenar lista de times\n");
        ml_free(match_list);
        return 1;
    }

    /*
    Relatório: imprime a tabela de classificação e o resumo do campeonato, e grava a tabela no
    arquivo classificacao.csv
    */
    // abre classificacao.csv para escrita (cria o arquivo ou apaga o conteúdo anterior)
    FILE *ranking_file = fopen("classificacao.csv", "w");
    
    // se não conseguir criar o arquivo, avisa no stderr e encerra com erro, liberando as listas
    if (ranking_file == NULL){
        fprintf(stderr, "problema abrindo classificacao.csv\n");
        ml_free(match_list);
        tl_free(ordered_list);
        return 1;
    }

    // cabeçalho da tabela: na tela, com colunas de largura fixa para ficarem alinhadas;
    // no arquivo, em CSV (separado por vírgulas e sem espaços de alinhamento)
    printf("%3s %2s %-*s %2s %2s %2s %3s %3s %3s %3s\n",
           "Pos", "ID", NAME_WIDTH, "Time", "V", "E", "D", "GM", "GS", "S", "PG");
    fprintf(ranking_file, "Pos,ID,Time,V,E,D,GM,GS,S,PG\n");

    // guardam os times que aparecem no resumo: campeão (ou líder), melhor ataque e melhor defesa
    Team *champion_or_leader = NULL;
    Team *best_attack = NULL;
    Team *best_defense = NULL;

    // serve para falar a posição do time na liga
    int position = 1;

    // percorre os times na ordem da classificação; para cada um, imprime e grava uma linha
    // da tabela e atualiza os destaques
    for (TeamNode *curr_node = tl_first(ordered_list); curr_node != NULL; curr_node = tl_next(curr_node)){
        Team *team = tl_node_team(curr_node);
        int id = team_id(team);
        const char *name = team_name(team);
        int wins = team_wins(team);
        int draws = team_draws(team);
        int losses = team_losses(team);
        int goals_scored = team_goals_scored(team);
        int goals_conceded = team_goals_conceded(team);
        int goal_diff = team_goal_diff(team);
        int points = team_points(team);

        // O printf alinha contando bytes, mas o "õ" ocupa 2 bytes e é 1 caractere. Somamos à
        // largura a diferença (bytes - caracteres) para a coluna ter NAME_WIDTH caracteres visíveis.
        int name_width = NAME_WIDTH + (int)strlen(name) - utf8_len(name);
        printf("%3d %2d %-*s %2d %2d %2d %3d %3d %3d %3d\n",
               position, id, name_width, name, wins, draws, losses, goals_scored, goals_conceded, goal_diff, points);

        // no arquivo, a mesma linha em CSV, sem espaços de alinhamento
        fprintf(ranking_file, "%d,%d,%s,%d,%d,%d,%d,%d,%d,%d\n",
                position, id, name, wins, draws, losses, goals_scored, goals_conceded, goal_diff, points);

        // Como os times chegam na ordem da classificação, o primeiro é o campeão (ou líder).
        // Em empate de ataque ou defesa, os sinais > e < estritos mantêm o time que já estava
        // guardado, que é o mais bem classificado (regra do enunciado).
        if (position == 1) {
            champion_or_leader = team;
        }
        if (best_attack == NULL || goals_scored > team_goals_scored(best_attack)) {
            best_attack = team;
        }
        if (best_defense == NULL || goals_conceded < team_goals_conceded(best_defense)) {
            best_defense = team;
        }

        position++;
    }
    
    fclose(ranking_file);

    int matches_played = 0;
    int biggest_diff = -1;
    int biggest_win_id = -1;
    const char *biggest_win_team1_name = "";
    const char *biggest_win_team2_name = "";
    int biggest_win_goals1 = 0;
    int biggest_win_goals2 = 0;

    for (MatchNode *match_node = ml_first(match_list); match_node != NULL; match_node = ml_next(match_node)) {
        Match *match = ml_node_match(match_node);
        int curr_match_id = match_id(match);
        int team1_goals = goals_t1(match);
        int team2_goals = goals_t2(match);
        int match_diff = (team1_goals > team2_goals) ? (team1_goals - team2_goals) : (team2_goals - team1_goals);

        matches_played++;

        // ml_insert coloca na cabeça, então a lista está na ordem inversa do arquivo: a primeira
        // partida do arquivo é a última a ser visitada. Por isso, no empate na diferença de gols,
        // ficamos com o menor ID, que é a primeira partida do arquivo (como pede o enunciado).
        // Isso assume que os IDs crescem ao longo do arquivo.
        if (match_diff > biggest_diff || (match_diff == biggest_diff && curr_match_id < biggest_win_id)) {
            Team *team1 = tl_find_by_id(ordered_list, id_t1(match));
            Team *team2 = tl_find_by_id(ordered_list, id_t2(match));
            // ignora a partida se algum dos times não existir na lista
            if (team1 != NULL && team2 != NULL) {
                biggest_diff = match_diff;
                biggest_win_id = curr_match_id;
                biggest_win_team1_name = team_name(team1);
                biggest_win_team2_name = team_name(team2);
                biggest_win_goals1 = team1_goals;
                biggest_win_goals2 = team2_goals;
            }
        }
    }

    // 10 times jogando todos contra todos em turno único: 10 * 9 / 2 = 45 partidas
    const int TOTAL_MATCHES = 45;

    printf("\n===== Resumo do campeonato =====\n");
    printf("Partidas disputadas: %d de %d\n", matches_played, TOTAL_MATCHES);

    // sem partidas disputadas, o resumo traz só a quantidade de partidas e o aviso
    if (matches_played == 0) {
        printf("Aviso: nenhuma partida foi disputada.\n");
    } else {
        if (champion_or_leader != NULL) {
            // só é "Campeão" quando todas as partidas foram disputadas; antes disso é "Líder"
            const char *title = (matches_played == TOTAL_MATCHES)
                                 ? "Campeão"
                                 : "Líder";
            printf("%s: %s (%d pontos)\n",
                   title, team_name(champion_or_leader), team_points(champion_or_leader));
        }
        if (best_attack != NULL) {
            printf("Melhor ataque: %s (%d gols marcados)\n",
                   team_name(best_attack), team_goals_scored(best_attack));
        }
        if (best_defense != NULL) {
            printf("Melhor defesa: %s (%d gols sofridos)\n",
                   team_name(best_defense), team_goals_conceded(best_defense));
        }
        if (biggest_diff >= 0) {
            printf("Maior goleada: %s %d x %d %s\n",
                   biggest_win_team1_name, biggest_win_goals1, biggest_win_goals2, biggest_win_team2_name);
        }
    }

    // libera o que resta: a lista de partidas (com as partidas) e a lista de times (com os
    // times). team_list já foi liberada dentro de league_ordered_list.
    ml_free(match_list);
    tl_free(ordered_list);

    return 0;
}
