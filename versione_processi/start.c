#include "main.h"

/* 
 * Funzione per la creazione delle pipes utilizzate per la gestione degli oggetti dinamici di scena.
 * Non riceve parametri in ingresso.  
 * Restituisce una struttura dati Pipes, contenente le singole pipes da utilizzare.   
*/
Pipes createPipes() {
    Pipes pipes;
    int i;

    // Allocazione dello spazio di memoria per la pipe dei coccodrilli
    pipes.crocodiles_pipe = (int**) malloc(NUM_CROCODILES * sizeof(int*));
    for (i = 0; i < NUM_CROCODILES; i++) {
        pipes.crocodiles_pipe[i] = (int*) malloc(2 * sizeof(int));
    }

    // Inizializzazione della pipe principale, utilizzata dai processi produttori
    if (pipe(pipes.main_pipe) == -1) {
        perror("Pipe call error");
        _exit(-2);
    }

    // Inizializzazione della pipe relativa ai proiettili 
    if (pipe(pipes.bullets_pipe) == -1) {
        perror("Pipe call error");
        _exit(-2);
    }

    // Inizializzazione della pipe relativa ai coccodrilli
    for (i = 0; i < NUM_CROCODILES; i++) {
        if (pipe(pipes.crocodiles_pipe[i]) == -1) {
            _exit(-2);
        }
    }

    return pipes;
}

/* 
 * Funzione per l'inizializzazione degli oggetti Rana, Vite, Tempo, Punteggio e Tane.
 * Riceve in ingresso un puntatore alla struttura dati Object da inizializzare, 
 * una struttura dati Screens rappresentante le diverse sottofinestre del gioco, 
 * e un puntatore alla struttura dati Globals da cui prende lo stato della partita.  
 * Non restituisce nulla in output.
*/
void objectsInitialization(Objects *objects, Screens screens, Globals *globals) {
    int i;

    // Inizializzazione della rana
    objects->frog.object_type = OBJ_FROG;
    objects->frog.pos.x = X_START;
    objects->frog.pos.y = Y_START;
    objects->frog.input = FROG_BULLET;
    objects->frog.old_pos.x = X_OFFSCREEN_LIMIT;
    objects->frog.old_pos.y = Y_OFFSCREEN_LIMIT;

    // Aggiornamento grafico della rana
    screenUpdate(objects->frog, screens);
    objects->frog.old_pos.x = objects->frog.pos.x;
    objects->frog.old_pos.y = objects->frog.pos.y;

    // Inizializzazione delle vite
    objects->lives.object_type = OBJ_LIVES;
    objects->lives.pos.y = objects->lives.old_pos.y = Y_LIVES;
    objects->lives.input = globals->lives; 
    screenUpdate(objects->lives, screens);

    // Inizializzazione del tempo
    objects->time.object_type = OBJ_TIME;
    objects->time.pos.y = objects->time.old_pos.y = Y_LIVES;
    objects->time.input = MAX_TIME;  
    screenUpdate(objects->time, screens);

    // Inizializzazione del punteggio
    objects->score.object_type = OBJ_SCORE;
    objects->score.pos.y = objects->time.old_pos.y = Y_SCORE;
    objects->score.input = globals->score; 
    screenUpdate(objects->score, screens);

    // Inizializzazione delle tane
    for (i = 0; i < NUM_DENS; i++) {
        objects->dens[i].object_number = i;
        objects->dens[i].object_type = OBJ_DEN;
        objects->dens[i].input = globals->den_status[i]; 
        switch (i) {
            case 0: objects->dens[i].pos.x = 2; break;
            case 1: objects->dens[i].pos.x = 12; break;
            case 2: objects->dens[i].pos.x = 22; break;
            case 3: objects->dens[i].pos.x = 32; break;
            case 4: objects->dens[i].pos.x = 42; break;
        }
        objects->dens[i].pos.y = Y_DENS;
        objects->dens[i].old_pos.x = objects->dens[i].pos.x;
        objects->dens[i].old_pos.y = objects->dens[i].pos.y;
        screenUpdate(objects->dens[i], screens);
    }
}

/* 
 * Funzione per la creazione delle code dei singoli flussi.
 * Non riceve parametri in ingresso. 
 * Restituisce una struttura dati Crocodiles_management, 
 * contenente informazioni che verranno usate per la creazione e gestione dei coccodrilli.   
*/
Crocodiles_management flowsQueueCreate() {
    Crocodiles_management crocodiles_management;
    int i;

    // Inizializzazione delle code e delle attese
    for (i = 0; i < NUM_FLOWS; i++) {
        crocodiles_management.flows_queue[i].front = NULL;
        crocodiles_management.flows_queue[i].back = NULL;
        crocodiles_management.flows_queue[i].count = 0;
    }

    // Impostazione della direzione della primo flusso (casuale)
    crocodiles_management.flow_direction = rand() % 2 == 0 ? RIGHT_TO_LEFT : LEFT_TO_RIGHT;

    // Impostazione delle velocità per ogni flusso
    int flow_speed[NUM_FLOWS];
    for (i = 0; i < NUM_FLOWS; i++) {
        flow_speed[i] = MIN_SPEED + rand() % (MAX_SPEED - MIN_SPEED + 1);
    }

    // Impostazione dei parametri per i coccodrilli
    for (i = 0; i < NUM_CROCODILES; i++) {
        crocodiles_management.parameters[i].river_flow = i % NUM_FLOWS; // Distribuzione ciclica
        crocodiles_management.parameters[i].identifier = i;

        // Alternanza delle direzioni per i flussi
        if (crocodiles_management.parameters[i].river_flow == 0) {
            crocodiles_management.parameters[i].direction = crocodiles_management.flow_direction;
        } else {
            crocodiles_management.parameters[i].direction = 
                (crocodiles_management.parameters[i - 1].direction == LEFT_TO_RIGHT) ? 
                RIGHT_TO_LEFT : 
                LEFT_TO_RIGHT;
        }

        // Assegnamento della velocità del flusso
        crocodiles_management.parameters[i].speed = flow_speed[crocodiles_management.parameters[i].river_flow];

        // Inserimento del coccodrillo nella coda del flusso corrispondente
        pushQueue(&crocodiles_management.flows_queue[crocodiles_management.parameters[i].river_flow], 
                  crocodiles_management.parameters[i]);
    }

    // Impostazione casuale dei tempi di attesa di generazione per ogni flusso
    for (i = 0; i < NUM_FLOWS; i++) {
        crocodiles_management.flows_queue_wait[i] = MIN_WAIT + rand() % (MAX_WAIT - MIN_WAIT + 1);
    }

    return crocodiles_management;
}

/* 
 * Funzione per la creazione grafica della scena di gioco.
 * Non riceve parametri in ingresso. 
 * Restituisce una struttura dati Screens, contenente la finestra principale e tutte le sottofinestre di gioco.   
*/
Screens screenCreate() {
    Screens screens;

    // Crea la finestra principale
    screens.main = newwin(MAX_Y, MAX_X, 0, CROCODILE_WIDTH);

    // Inizializzazione dei colori
    init_pair(1, COLOR_BLACK, COLOR_GREEN);
    init_pair(2, COLOR_BLACK, COLOR_BLUE);
    init_pair(3, COLOR_BLACK, COLOR_RED);
    init_pair(4, COLOR_WHITE, COLOR_BLACK);
    init_pair(5, COLOR_BLACK, COLOR_YELLOW);

    // Viene disegnato il bordo della finestra principale
    box(screens.main, 0, 0);

    // Viene stampato a video il titolo del gioco
    mvwprintw(screens.main, 2, 6, " ____  ___   ___   __    __    ____  ___  ");
    mvwprintw(screens.main, 3, 6, "| |_  | |_) / / \\ / /`_ / /`_ | |_  | |_) ");
    mvwprintw(screens.main, 4, 6, "|_|   |_| \\ \\_\\_/ \\_\\_/ \\_\\_/ |_|__ |_| \\ ");
    wrefresh(screens.main);

    // Creazione delle sottosfinestre di gioco 

    // Tane
    screens.dens = derwin(screens.main, DENS, MAX_X-2, TITLE, 1);
    wbkgd(screens.dens, COLOR_PAIR(YELLOW));
    wrefresh(screens.dens);

    // Sponda Alta
    screens.upperSide = derwin(screens.main, UPPER_SIDE, MAX_X-2, TITLE + DENS, 1);
    wbkgd(screens.upperSide, COLOR_PAIR(GREEN));
    wrefresh(screens.upperSide);

    // Fiume
    screens.river = derwin(screens.main, RIVER, MAX_X-2,  TITLE + DENS + UPPER_SIDE, 1);
    wbkgd(screens.river, COLOR_PAIR(BLUE));
    wrefresh(screens.river);

    // Sponda Bassa
    screens.lowerSide = derwin(screens.main, LOWER_SIDE, MAX_X-2, TITLE + DENS + UPPER_SIDE + RIVER, 1);
    wbkgd(screens.lowerSide, COLOR_PAIR(GREEN));
    wrefresh(screens.lowerSide);

    // Info
    screens.info = derwin(screens.main, INFO, MAX_X-2, TITLE + DENS + UPPER_SIDE + RIVER + LOWER_SIDE, 1);
    wbkgd(screens.info, COLOR_PAIR(RED));
    wrefresh(screens.info);

    return screens;
}
