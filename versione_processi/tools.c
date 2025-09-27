#include "main.h"

/* 
 * Funzione per scalare correttamente lo schermo in modo che rispetti i requisiti di dimensioni minime.
 * Non riceve parametri in ingresso. 
 * Non restituisce parametri in uscita. 
*/
void warningScreenDimesion() {
    int x, y;
    float proportion;

    do {
        getmaxyx(stdscr, y, x);
        clear();

        // Controllo larghezza
        if (x < MAX_X + 1) {
            mvprintw(y / 4, (x / 4) + 2, "Espandere");
            mvprintw((y / 4) + 1, (x / 4) + 2, "larghezza");
            mvprintw((y / 4) + 2, (x / 4) + 2, "terminale");
        }

        // Controllo altezza
        if (y < MAX_Y + 1) {
            proportion = (3.0 / 4.0) * y;
            mvprintw(proportion, (x / 4) + 2, "Espandere");
            mvprintw(proportion + 1, (x / 4) + 2, "altezza");
            mvprintw(proportion + 2, (x / 4) + 2, "terminale");
        }

        refresh();
        usleep(20000);

    } while (y < MAX_Y + 1 || x < MAX_X + 1);
}

/* 
 * Funzione dedicata alla rappresentazione del menu di gioco.
 * Non riceve parametri in ingresso.
 * Restituisce un valore intero, utilizzato per decidere se uscire o meno dal ciclo di gioco. 
*/
int menu() {
    WINDOW *main, *start_win, *instructions_win, *exit_win;
    char **options;
    int selected_button, selected = 0, i;

    // Allocazione della memoria e inizializzazione
    options = (char **) calloc(NUM_OPT, sizeof (char*));

    options[START] = "START\0";
    options[INSTRUCTIONS] = "INSTRUCTIONS\0";
    options[EXIT] = "EXIT\0";
    
    // Creazione della finestra principale e delle 3 sottofinestre 
    main = newwin(MAX_Y, MAX_X, 0, CROCODILE_WIDTH);
    start_win = derwin(main,SELECTION_HEIGHT, MENU_WIDTH, (MAX_Y / 3) + 1, MAX_X / 3);
    instructions_win = derwin(main, SELECTION_HEIGHT, MENU_WIDTH, (MAX_Y / 3) + 1 + SELECTION_HEIGHT, MAX_X / 3);
    exit_win = derwin(main, SELECTION_HEIGHT, MENU_WIDTH, (MAX_Y / 3) + 1 + (SELECTION_HEIGHT * 2), MAX_X / 3);

    while (true) {
        refresh();

        box(main, 0, 0);
        box(start_win, 0, 0);
        box(instructions_win, 0, 0);
        box(exit_win, 0, 0);
        
        // Grafica dei tasti (non selezionati)
        mvwprintw(start_win, 1, 6, options[START]);
        mvwprintw(instructions_win, 1, 3, options[INSTRUCTIONS]);
        mvwprintw(exit_win, 1, 7, options[EXIT]);

        wrefresh(main);
        wrefresh(start_win);
        wrefresh(instructions_win);
        wrefresh(exit_win);
        
        // Titolo 
        mvwprintw(main , 1, 5, " _____ ____  ____  _____ _____ _____ ____"); 
        mvwprintw(main , 2, 5, "/    //  __\\/  _ \\/  __//  __//  __//  __\\");
        mvwprintw(main , 3, 5, "|  __\\|  \\/|| / \\|| |  _| |  _|  \\  |  \\/|");
        mvwprintw(main , 4, 5, "| |   |    /| \\_/|| |_//| |_//|  /_ |    /");
        mvwprintw(main , 5, 5, "\\_/   \\_/\\_\\\\____/\\____\\\\____\\\\____\\\\_/\\_\\");

        mvwprintw(main, 7, 8, " _  __ __    _  _  __ ________ _    ");
        mvwprintw(main, 8, 8, "|_)|_ (_ | ||_)|_)|_ /   |  | / \\|\\|");
        mvwprintw(main, 9, 8, "| \\|____)|_|| \\| \\|__\\__ | _|_\\_/| |");

        // Rana --> (viva)
        mvwprintw(main, MAX_Y - 15, 11, "           .--._.--.");
        mvwprintw(main, MAX_Y - 14, 11, "          ( O     O )");
        mvwprintw(main, MAX_Y - 13, 11, "          /   . .   \\");
        mvwprintw(main, MAX_Y - 12, 11, "         .`._______.'.");
        mvwprintw(main, MAX_Y - 11, 11, "        /(           )\\");
        mvwprintw(main, MAX_Y - 10, 11, "      _/  \\  \\   /  /  \\_");
        mvwprintw(main, MAX_Y - 9, 11, "   .~   `  \\  \\ /  /  '   ~.");
        mvwprintw(main, MAX_Y - 8, 11, "  {    -.   \\  V  /   .-    }");
        mvwprintw(main, MAX_Y - 7, 11, "_ _`.    \\  |  |  |  /    .'_ _");
        mvwprintw(main, MAX_Y - 6, 11, ">_       _} |  |  | {_       _<");
        mvwprintw(main, MAX_Y - 5, 11, " /. - ~ ,_-'  .^.  `-_, ~ - .\\");
        mvwprintw(main, MAX_Y - 4, 11, "         '-'|/   \\|`-`");

        wrefresh(main);

        // Grafica dei tasti (selezionati)
        for (i = 0; i < NUM_OPT; i++) {
            if (i == selected) {
                if (i == START) {
                    wattron(start_win, A_REVERSE);
                    mvwprintw(start_win, 1, 6, options[i]);
                    wrefresh(start_win);

                    wattroff(start_win, A_REVERSE);
                } else if (i == INSTRUCTIONS) {
                    wattron(instructions_win, A_REVERSE);
                    mvwprintw(instructions_win, 1, 3, options[i]);
                    wrefresh(instructions_win);

                    wattroff(instructions_win, A_REVERSE);
                } else {
                    wattron(exit_win, A_REVERSE);
                    mvwprintw(exit_win, 1, 7, options[i]);
                    wrefresh(exit_win);

                    wattroff(exit_win, A_REVERSE);
                }
            }
        }

        // Movimento nel menu di gioco
        switch (selected_button = getch()) {
            case KEY_UP:
                if (selected > 0) {
                    selected--;
                }
                break;

            case KEY_DOWN:
                if (selected < 2) {
                    selected++;
                }
                break;

            default:
                break;
        }

        // Conferma della selezione
        if (selected_button == 10) {
            if (selected == START) {
                wclear(main);
                wclear(start_win);
                wclear(instructions_win);
                wclear(exit_win);

                delwin(main);
                delwin(start_win);
                delwin(instructions_win);
                delwin(exit_win);

                return START;

            } else if (selected == INSTRUCTIONS) {
                instructions();
                refresh();
            } else {
                wclear(main);
                wclear(start_win);
                wclear(instructions_win);
                wclear(exit_win);

                delwin(main);
                delwin(start_win);
                delwin(instructions_win);
                delwin(exit_win);

                return EXIT;
            }
        }
    }
}

/* 
 * Funzione dedicata alla rappresentazione delle istruzioni di gioco.
 * Non riceve parametri in ingresso. 
 * Non restituisce parametri in uscita. 
*/
void instructions() {
    WINDOW *instructions_win;

    // Creazione finestra istruzioni
    instructions_win = newwin(MAX_Y, MAX_X, 0, CROCODILE_WIDTH);
    box(instructions_win, 0, 0);
    refresh();

    // Descrizione del gioco e dei comandi da utilizzare
    mvwprintw(instructions_win, 1, 12,  "       SCOPO DEL GIOCO       ");
    mvwprintw(instructions_win, 3, 12,  "L'obiettivo del gioco consiste");
    mvwprintw(instructions_win, 4, 12, " nel condurre una rana verso ");
    mvwprintw(instructions_win, 5, 12, "       la propria tana.       ");
    mvwprintw(instructions_win, 6, 12, "  La rana dovra' attraversare  ");
    mvwprintw(instructions_win, 7, 12, " un fiume saltando sopra a dei ");
    mvwprintw(instructions_win, 8, 12, "coccodrilli, attenzione questi");
    mvwprintw(instructions_win, 9, 12, "    possono sparare! Chiudi    ");
    mvwprintw(instructions_win, 10, 12, " tutte le tane e avrai vinto! ");
    mvwprintw(instructions_win, 12, 12, "           COMANDI           ");
    mvwprintw(instructions_win, 14, 12, "  Usare i tasti direzionali  ");
    mvwprintw(instructions_win, 15, 12, "     per muovere la rana.     ");
    mvwprintw(instructions_win, 16, 12, "     Utilizzare la barra     ");
    mvwprintw(instructions_win, 17, 12, "   spaziatrice per sparare   ");
    mvwprintw(instructions_win, 18, 12, "        due proiettili.        ");
    mvwprintw(instructions_win, 19, 12, "   Premere i tasti 'p' e 'q'   ");
    mvwprintw(instructions_win, 20, 12, "rispettivamente per mettere in");
    mvwprintw(instructions_win, 21, 12, "   pausa o uscire dal gioco.  ");

    mvwprintw(instructions_win, MAX_Y - 15, 11, "           .--._.--.");
    mvwprintw(instructions_win, MAX_Y - 14, 11, "          ( O     O )");
    mvwprintw(instructions_win, MAX_Y - 13, 11, "          /   . .   \\");
    mvwprintw(instructions_win, MAX_Y - 12, 11, "         .`._______.'.");
    mvwprintw(instructions_win, MAX_Y - 11, 11, "        /(           )\\");
    mvwprintw(instructions_win, MAX_Y - 10, 11, "      _/  \\  \\   /  /  \\_");
    mvwprintw(instructions_win, MAX_Y - 9, 11, "   .~   `  \\  \\ /  /  '   ~.");
    mvwprintw(instructions_win, MAX_Y - 8, 11, "  {    -.   \\  V  /   .-    }");
    mvwprintw(instructions_win, MAX_Y - 7, 11, "_ _`.    \\  |  |  |  /    .'_ _");
    mvwprintw(instructions_win, MAX_Y - 6, 11, ">_       _} |  |  | {_       _<");
    mvwprintw(instructions_win, MAX_Y - 5, 11, " /. - ~ ,_-'  .^.  `-_, ~ - .\\");
    mvwprintw(instructions_win, MAX_Y - 4, 11, "         '-'|/   \\|`-`");
    mvwprintw(instructions_win, MAX_Y - 2, (MAX_X / 2)-10, "Premere ESC per uscire");
    wrefresh(instructions_win);

    // Uscita dalla finestra tramite tasto ESC
    while (getch() != 27);
    delwin(instructions_win);
    clear();
}

/* 
 * Funzione di supporto grafico ,utilizzata per adattare la coordinata y 
 * di un oggetto alla corretta sottofinestra di appartenenza.
 * Riceve in ingresso la coordinata y iniziale, la struttura dati Screens, 
 * e una matrice a finestre in cui verrà salvata la sottofinestra corrispondente.
 * Restituisce in uscita la coordinata y adattata. 
*/
int whichScreen(int y, Screens screens, WINDOW **which_screen) {
   int screen_y;

    // Controlli a cascata per trovare la sottofinestra corretta
    if (y < TITLE + DENS) {
        screen_y = y - TITLE;          // Salvataggio della y adattata
        *which_screen = screens.dens;  // Salvataggio della sottofinestra
    } else if (y < TITLE + DENS + UPPER_SIDE) {
        screen_y = y - (TITLE + DENS);
        *which_screen = screens.upperSide;
    } else if (y < TITLE + DENS + UPPER_SIDE + RIVER) {
        screen_y = y - (TITLE + DENS + UPPER_SIDE);
        *which_screen = screens.river;
    } else if (y < TITLE + DENS + UPPER_SIDE + RIVER + LOWER_SIDE) {
        screen_y = y - (TITLE + DENS + UPPER_SIDE + RIVER);
        *which_screen = screens.lowerSide;
    } else {
        screen_y = y - (TITLE + DENS + UPPER_SIDE + RIVER + LOWER_SIDE);
        *which_screen = screens.info;
    }

    return screen_y;
}

/* 
 * Funzione che si occupa di verificare se la rana è sopra ad un coccodrillo.
 * Riceve in ingresso un puntatore alla struttura dati Objects 
 * e un puntatore alla variabile intera di controllo.
 * Non restituisce parametri in uscita. 
*/
void frogOnCrocodileCheck(Objects *objects, int *frog_on_crocodile) {
    // Viene inizializzata a false
    *frog_on_crocodile = FROG_NOT_ON_CROCODILE;

    // Ciclo di verifica per vedere se la rana è sopra ad un coccodrillo
    for (int i = 0; i < NUM_CROCODILES; i++) {
        if (objects->crocodiles[i].pos.y == objects->frog.pos.y) {
            if (objects->frog.pos.x >= objects->crocodiles[i].pos.x &&
                objects->frog.pos.x+3 <= objects->crocodiles[i].pos.x + CROCODILE_WIDTH) {
                *frog_on_crocodile = i; // Indica l'indice del coccodrillo
                break;
            }
        }
    }
}

/* 
 * Funzione che si occupa di sincronizzare il movimento della rana con quello del coccodrillo.
 * Riceve in ingresso:
 * - un puntatore alla struttura dati Objects 
 * - una struttura dati Screen 
 * - una variabile intera indicante il coccodrillo 
 * - una variabile intera di controllo
 * Non restituisce parametri in uscita. 
*/
void frogOnCrocodileMovement(Objects* objects, Screens screens, int crocodile, int frog_on_crocodile) {
    if (frog_on_crocodile == crocodile) {
        // Viene calcolato il movimento del coccodrillo
        int movement = objects->crocodiles[crocodile].pos.x - objects->crocodiles[crocodile].old_pos.x;

        // Viene controllato se la rana uscirebbe dai bordi proseguendo col moto del coccodrillo
        if ((objects->frog.pos.x + movement < 0) || 
            (objects->frog.pos.x + 3 + movement > MAX_X-2)) {
            // La rana smette di seguire il coccodrillo
            movement = 0;
        }

        // Si applica lo stesso movimento alla rana
        objects->frog.pos.x += movement;

        // Viene aggiornata la posizione precedente della rana
        objects->frog.old_pos.x = objects->frog.pos.x;
        objects->frog.old_pos.y = objects->frog.pos.y;

        // Viene aggiornata la grafica della rana
        screenUpdate(objects->frog, screens);
    }
}

/* 
 * Funzione che si occupa di reinserire i coccodrilli nelle code dei vari flussi.
 * Riceve in ingresso un puntatore alla struttura dati Crocodiles_management, 
 * un puntatore alla struttura dati Objects e una variabile intera che identifica il coccodrillo.
 * Non restituisce parametri in uscita. 
*/
void crocodilesCheck(Crocodiles_management *crocodiles_management, Objects *objects, int which_crocodile) {
    // Viene controllato se il coccodrillo è uscito dallo schermo
    if (objects->crocodiles[which_crocodile].input == 1) {
        // Si ricava il flusso di appartenenza del coccodrillo
        int current_flow = crocodiles_management->parameters[which_crocodile].river_flow;

        // Si reinserisce il coccodrillo nella coda del flusso corretto
        pushQueue(&crocodiles_management->flows_queue[current_flow], crocodiles_management->parameters[which_crocodile]);
    }
}

/* 
 * pushQueue per inserire nella coda i parametri del coccodrillo.
 * Riceve in ingresso un puntatore alla struttura dati Queue, 
 * e una struttura dati Crocodile_par.
 * Non restituisce parametri in uscita. 
*/
void pushQueue(Queue* queue, Crocodiles_par crocodile) {
    Node *new_node = NULL;

    new_node = (Node*) malloc(1 * sizeof(Node));

    new_node->data = crocodile;
    new_node->link = NULL;

    if (queue->count == 0) {
        queue->front = new_node;
        queue->back = new_node;
    } else {
        queue->back->link = new_node;
        queue->back = new_node;
    }

    queue->count++;
}

/* 
 * popQueue per rimuovere i parametri di un coccodrillo dalla coda.
 * Riceve in ingresso un puntatore alla struttura dati Queue.
 * Restituisce in uscita una struttura dati Crocodile_par, con i parametri appena rimossi. 
*/
Crocodiles_par popQueue(Queue* queue) {
    Node *temp_node = NULL;

    Crocodiles_par deleted_crocodile;

    temp_node = queue->front;
    deleted_crocodile = queue->front->data;

    if (queue->count == 1)
    {
        queue->front = NULL;
        queue->back = NULL;
    } else
    {
        queue->front = queue->front->link;
    }

    queue->count--;
    free(temp_node);

    return deleted_crocodile;
}

/* 
 * Funzione per rimuovere dalla coda i coccodrilli al momento opportuno e reinserirli in gioco.
 * Riceve in ingresso un puntatore alla struttura dati Crocodiles_management e la pipe dei coccodrilli.
 * Non restituisce nulla in uscita. 
*/
void flowsCheck(Crocodiles_management *crocodiles_management, int **crocodiles_pipe) {
    int i;
    
    // Vengono controllai ciclicamente tutti i flussi
    for (i = 0; i < NUM_FLOWS; i++) {
        if (crocodiles_management->flows_queue[i].count > 0 && crocodiles_management->flows_queue_wait[i] == 0) {
            
            // Vengono recuperati i parametri relativi al coccodrillo rimosso dalla coda
            crocodiles_management->deleted_parameters = popQueue(&crocodiles_management->flows_queue[i]);
            crocodiles_management->flows_queue_wait[i] = MIN_WAIT + rand()% (MAX_WAIT - MIN_WAIT + 1);
            
            // Vengono scritti sulla pipe i parametri (e quindi il coccodrilli) da ristampare graficamente
            write(crocodiles_pipe[crocodiles_management->deleted_parameters.identifier][WRITE], &crocodiles_management->deleted_parameters, sizeof(Crocodiles_par));
        }
    }
}

/* 
 * Funzione per decrementare i tempi di attesa dei singoli flussi.
 * Riceve in ingresso un puntatore alla struttura dati Crocodiles_management.
 * Non restituisce parametri in uscita. 
*/
void decreaseFlowsWait(Crocodiles_management *crocodiles_management) {
    int i;

    // Controllo ciclico del timer di ogni flusso
    for (i = 0; i < NUM_FLOWS; i++) {
        if (crocodiles_management->flows_queue[i].count > 0) {
            crocodiles_management->flows_queue_wait[i] --;
        }
    }
}

/* 
 * Funzione per aggiungere un nuovo proiettile alla lista concatenata dei proiettili.
 * Riceve in ingresso un puntatore alla struttura dati Linked_list 
 * e una struttura dati sprite rappresentante il nuovo proiettile.
 * Restituisce in uscita un puntatore alla struttura dati Sprite, con il nuovo nodo. 
*/
Sprite* addBullet(Linked_list *list, Sprite data) {
    List_node *new_node, *temp_node = list->front;

    new_node = (List_node*) malloc(1 * sizeof(List_node));
    new_node->data = (Sprite*) malloc(1 * sizeof(Sprite));

    *new_node->data = data;
    new_node->link = NULL;

    
    if (list->front == NULL) {
        list->front = new_node;

    } else {
        while (temp_node->link != NULL) {
            temp_node = temp_node->link;
        }

        temp_node->link = new_node;
    }
    
    list->count++;
    return new_node->data;
}

/* 
 * Funzione per rimuovere un proiettile dalla lista concatenata dei proiettili.
 * Riceve in ingresso un puntatore alla struttura dati Linked_list 
 * e una variabile intera per identificare il proiettile da rimuovere.
 * Restituisce in uscita un intero indicante se l'operazione è andata a buon fine. 
*/
int removeBullet(Linked_list *list, int identifier) {
    List_node *prev = NULL, *current = list->front;

    while (current != NULL && current->data->object_number != identifier) {
        prev = current;
        current = current->link;
    }

    // Nodo non trovato
    if (current == NULL) {
        return NOT_FOUND;
    }

    // Nodo trovato 
    if (prev == NULL) {
        // Primo nodo della lista
        list->front = current->link;

    } else {
        // Qualsiasi altro nodo
        prev->link = current->link;
    }

    list->count--;

    free(current->data);
    free(current);

    return FOUND;
}

/* 
 * Funzione per cercare un proiettile all'interno della lista concatenata dei proiettili.
 * Riceve in ingresso un puntatore alla struttura dati Linked_list 
 * e una variabile intera per identificare il proiettile da cercare.
 * Restituisce in uscita un puntatore alla struttura dati Sprite, eventualmente con il nodo trovato. 
*/
Sprite* searchBullet(Linked_list *list, int identifier) {
    List_node *temp_node = list->front;

    // Lista vuota
    if (list->front == NULL) {
        return NULL; 
    }

    while (temp_node != NULL && temp_node->data->object_number != identifier) {
        temp_node = temp_node->link;
    }

    // Nodo non trovato
    if (temp_node == NULL) {
        return NULL;
    } else {
        // Nodo trovato
        return temp_node->data;
    }
}

/* 
 * Funzione per terminare il processo associato ad un proiettile.
 * Riceve in ingresso:
 * - un puntatore alla struttura dati Linked_list 
 * - una struttura dati Screens
 * - una struttura dati Sprite
 * Non restituisce nulla in uscita. 
*/
void killBullet(Linked_list *bullets, Screens screens, Sprite bullet) {
    // Aggiornamento delle coordinate del proiettile 
    bullet.old_pos.y = bullet.pos.y;
    bullet.old_pos.x = bullet.pos.x;
    bullet.pos.y = Y_OFFSCREEN_LIMIT;
    bullet.pos.x = X_OFFSCREEN_LIMIT;

    screenUpdate(bullet, screens); // Aggiornamento grafico per rimuovere il proiettile
    kill(bullet.input, SIGKILL); // Kill del processo del proiettile
    removeBullet(bullets, bullet.object_number); // Rimozione del proiettile dalla lista
    refresh();
}

/* 
 * Funzione per l'aggiornamento ed eventuale creazione della classifica di gioco.
 * Riceve in ingresso un puntatore ad interi rappresentante il nuovo punteggio ottenuto.
 * Non restituisce nulla in uscita.  
*/
void updateScoreboard(int *score) {
    // Inizializzazione classifica e podio
    int scoreboard[NUM_PODIUM] = {0};  
    const char *defaultNames[NUM_PODIUM] = {"FIRST", "SECOND", "THIRD"};
    
    // Modalità append plus per recuperare i punteggi o creare un nuovo file se non esistente 
    FILE *file = fopen("Scoreboard.txt", "a+");
    if (file == NULL) {
        perror("Errore apertura file per la lettura della classifica");
        return;
    }

    // Viene riportato il puntatore all'inizio del file prima della sua lettura
    rewind(file); 

    // Lettura e caricamento della classifica corrente 
    for (int i = 0; i < NUM_PODIUM; i++) {
        if (fscanf(file, "%*s %d", &scoreboard[i]) != 1) {
            scoreboard[i] = 0;  // Viene impostato il punteggio a 0 se la lettura fallisce
        }
    }

    fclose(file);

    // Aggiunta del nuovo punteggio alla classifica
    int tempScore = *score;

    // Aggiornamento della classifica in base al nuovo punteggio ottenuto
    for (int i = 0; i < NUM_PODIUM; i++) {
        if (tempScore > scoreboard[i]) {
            for (int j = NUM_PODIUM - 1; j > i; j--) {
                scoreboard[j] = scoreboard[j-1];
            }
            
            scoreboard[i] = tempScore; // Inserimento del nuovo punteggio
            break;
        }
    }

    // Salvataggio della classifica aggiornata nel file
    file = fopen("Scoreboard.txt", "w");
    if (file == NULL) {
        perror("Errore apertura file per il salvataggio della classifica");
        return;
    }

    // Scrittura della classifica aggiornata
    for (int i = 0; i < NUM_PODIUM; i++) {
        fprintf(file, "%s %d\n", defaultNames[i], scoreboard[i]);
    }

    fclose(file); 
}
