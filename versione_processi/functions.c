#include "main.h"

/* 
 * Funzione per la gestione dei tasti input.
 * Riceve in ingresso un puntatore ad interi alla pipe principale di gioco.
 * Non restituisce nulla in uscita.  
*/
void inputFunction(int *main_pipe) {
    Sprite button;
    int selected_button, repeat = CONTINUE, i;
    button.object_type = OBJ_BUTTON;

    while (true) {
        do {
            selected_button = getch();
            repeat = CONTINUE;

            // Controllo dei tasti funzione
            switch (selected_button) {
                case KEY_UP:
                    button.input = UP;
                    break;

                case KEY_DOWN:
                    button.input = DOWN;
                    break;

                case KEY_LEFT:
                    button.input = LEFT;
                    break;

                case KEY_RIGHT:
                    button.input = RIGHT;
                    break;

                case 32:
                    button.input = SPACE;
                    break;

                case (int) 'q':
                    button.input = QUIT;
                    break;

                case (int) 'p':
                    button.input = PAUSE;
                    break;    

                default:
                    repeat = REPEAT;
                    break;
            }
        } while (repeat == REPEAT);

        // Scrittura nella pipe principale
        write (main_pipe[WRITE], &button, sizeof (Sprite));
    }
}

/* 
 * Funzione per la gestione dei vari tipi di proiettile e loro movimento nello schermo di gioco.
 * Riceve in ingresso un puntatore ad interi alla pipe principale di gioco,
 * una struttura dati Sprite ed una variavile intera per identificare il proiettile.
 * Non restituisce nulla in uscita.  
*/
void bulletFunction(int *main_pipe, Sprite buffer, int identifier) {
    Sprite bullet;
    pid_t pid;

    // Proiettili generati dalla rana
    if (buffer.input == FROG_BULLET) {
        // Processo per il proiettile verso destra
        pid = fork();
        if (pid == 0) { 
            // Processo figlio per il proiettile destro
            bullet.input = getpid();
            bullet.object_number = identifier;
            bullet.object_type = OBJ_FROG_BULLET;
            bullet.direction = LEFT_TO_RIGHT;

            // Posizione di partenza del proiettile destro
            bullet.pos.x = buffer.pos.x + 2;
            bullet.pos.y = buffer.pos.y;

            // Aggiornamento vecchie posizioni
            bullet.old_pos.x = X_OFFSCREEN_LIMIT;
            bullet.old_pos.y = Y_OFFSCREEN_LIMIT;

            // Gestione del movimento
            while (bullet.pos.x <= MAX_X) {
                bullet.pos.x += 1;
                write(main_pipe[WRITE], &bullet, sizeof(Sprite));
                bullet.old_pos.x = bullet.pos.x;
                bullet.old_pos.y = bullet.pos.y;
                usleep(200000); // Velocità del proiettile
            }

            // Proiettile uscito dallo schermo di gioco (da eliminare)
            bullet.pos.x = X_OFFSCREEN_LIMIT;
            bullet.pos.y = Y_OFFSCREEN_LIMIT;
            write(main_pipe[WRITE], &bullet, sizeof(Sprite));
            exit(0);
        }

        // Processo per il proiettile verso sinistra
        bullet.input = getpid();
        bullet.object_number = identifier + 1;
        bullet.object_type = OBJ_FROG_BULLET;
        bullet.direction = RIGHT_TO_LEFT;
        bullet.pos.x = buffer.pos.x;
        bullet.pos.y = buffer.pos.y;
        bullet.old_pos.x = X_OFFSCREEN_LIMIT;
        bullet.old_pos.y = Y_OFFSCREEN_LIMIT;

        while (bullet.pos.x >= 0) {
            bullet.pos.x -= 1;
            write(main_pipe[WRITE], &bullet, sizeof(Sprite));
            bullet.old_pos.x = bullet.pos.x;
            bullet.old_pos.y = bullet.pos.y;
            usleep(200000); 
        }

        bullet.pos.x = X_OFFSCREEN_LIMIT;
        bullet.pos.y = Y_OFFSCREEN_LIMIT;
        write(main_pipe[WRITE], &bullet, sizeof(Sprite));
        exit(0);
    } else {
        // Proiettili generati dai coccodrilli 
        bullet.object_type = OBJ_CROCODILE_BULLET;
        bullet.object_number = identifier;
        bullet.input = getpid();
        bullet.pos.x = buffer.pos.x;
        bullet.pos.y = buffer.pos.y;
        bullet.old_pos.x = X_OFFSCREEN_LIMIT;
        bullet.old_pos.y = Y_OFFSCREEN_LIMIT;

        while (bullet.pos.x >= 0 && bullet.pos.x <= MAX_X) {
            bullet.pos.x += buffer.direction;
            write(main_pipe[WRITE], &bullet, sizeof(Sprite));
            bullet.old_pos.x = bullet.pos.x;
            bullet.old_pos.y = bullet.pos.y;
            usleep(200000); 
        }

        bullet.pos.x = X_OFFSCREEN_LIMIT;
        bullet.pos.y = Y_OFFSCREEN_LIMIT;
        write(main_pipe[WRITE], &bullet, sizeof(Sprite));
        exit(0);
    }
}

/* 
 * Funzione per la gestione dei coccodrilli e loro movimento nello schermo di gioco.
 * Riceve in ingresso:
 * - una variabile intera per identificare il coccodrilli
 * - un puntatore ad interi alla pipe dei coccodrilli
 * - un puntatore ad interi alla pipe principale di gioco
 * - una struttura dati Globals rappresentante lo stato della partita.
 * Non restituisce nulla in uscita.  
*/
void crocodileFunction(int which_crocodile, int *crocodiles_pipe, int *main_pipe, Globals *globals) {
    Sprite crocodile, bullet;
    Crocodiles_par parameters;
    int end = 0, delay = 0;
    srand(getpid());

    // Cooldown per evitare la generazione troppo frequente
    int cooldown = MIN_COOLDOWN + rand() % (MAX_COOLDOWN - MIN_COOLDOWN + 1);

    crocodile.object_type = OBJ_CROCODILE;
    crocodile.object_number = which_crocodile;

    // Inizializzazione del proiettile
    bullet.object_type = OBJ_BUTTON;
    bullet.input = CROCODILE_INPUT;

    while (true) {
        end = 0;

        read(crocodiles_pipe[READ], &parameters, sizeof(Crocodiles_par));

        // Direzione e velocità del coccodrillo
        crocodile.direction = parameters.direction;
        int speed = parameters.speed * 100000;

        // Collocazione dei coccodrilli nel flusso corretto
        switch (parameters.river_flow) {
            case FLOW_1: crocodile.pos.y = Y_FLOW_1; break;
            case FLOW_2: crocodile.pos.y = Y_FLOW_2; break;
            case FLOW_3: crocodile.pos.y = Y_FLOW_3; break;
            case FLOW_4: crocodile.pos.y = Y_FLOW_4; break;
            case FLOW_5: crocodile.pos.y = Y_FLOW_5; break;
            case FLOW_6: crocodile.pos.y = Y_FLOW_6; break;
            case FLOW_7: crocodile.pos.y = Y_FLOW_7; break;
            case FLOW_8: crocodile.pos.y = Y_FLOW_8; break;
        }

        // Distanziamento dei coccodrilli appartenenti ad uno stesso flusso
        if (which_crocodile >= NUM_FLOWS) {
            // Viene calcolato un nuovo delay basato sulla velocità
            if (speed == 300000) {
                delay = CROCODILE_WIDTH + 3; 
            } else if (speed == 400000) {
                delay = 2*CROCODILE_WIDTH; 
            } else {
                delay = 3*CROCODILE_WIDTH; 
            }

            // Applicazione del ritardo rispetto ai primi 8 coccodrilli
            if (crocodile.direction == LEFT_TO_RIGHT) {
                crocodile.pos.x = -CROCODILE_WIDTH - delay; 
            } else {
                crocodile.pos.x = MAX_X - 2 + delay; 
            }
        } else {
            if (crocodile.direction == LEFT_TO_RIGHT) {
                crocodile.pos.x = -CROCODILE_WIDTH; 
            } else {
                crocodile.pos.x = MAX_X - 2; 
            }
        }

        // Aggiornamento vecchie coordinate
        crocodile.old_pos.x = X_OFFSCREEN_LIMIT;
        crocodile.old_pos.y = Y_OFFSCREEN_LIMIT;

        // Flag indicante se il coccodrillo è in gioco o meno
        crocodile.input = 0;

        // Scrittura della posizione iniziale del coccodrillo
        write(main_pipe[WRITE], &crocodile, sizeof(Sprite));

        crocodile.old_pos.x = crocodile.pos.x;
        crocodile.old_pos.y = crocodile.pos.y;

        // Movimento del coccodrillo
        while (end == 0) {
            usleep(speed); // Velocità del coccodrillo

            crocodile.pos.x += crocodile.direction;

            if ((crocodile.direction == LEFT_TO_RIGHT && crocodile.pos.x >= MAX_X) ||
                (crocodile.direction == RIGHT_TO_LEFT && crocodile.pos.x+CROCODILE_WIDTH <= 0)) {
                end++;
            }

            write(main_pipe[WRITE], &crocodile, sizeof(Sprite));

            crocodile.old_pos.x = crocodile.pos.x;
            crocodile.old_pos.y = crocodile.pos.y;

            // Generazione casuale del proiettile
            if (cooldown <= 0) {  // Solo se il cooldown è a zero
                if (rand() % 100 == 0 && crocodile.pos.x + CROCODILE_WIDTH >= 0 && crocodile.pos.x <= MAX_X) { 
                    bullet.direction = crocodile.direction;
                    if (bullet.direction == LEFT_TO_RIGHT) {
                        bullet.pos.x = crocodile.pos.x + CROCODILE_WIDTH;
                    } else {
                        bullet.pos.x = crocodile.pos.x;
                    }

                    bullet.pos.y = crocodile.pos.y;

                    write(main_pipe[WRITE], &bullet, sizeof(Sprite));

                    // Reimpostazione del cooldown con un valore casuale 
                    cooldown = MIN_COOLDOWN + rand() % (MAX_COOLDOWN - MIN_COOLDOWN + 1);
                }
            } else {
                cooldown--;  // Decrementa il cooldown
            }
        }

        // Coccodrillo fuori dal campo di gioco e da reinserire nella coda
        crocodile.input = 1;

        write(main_pipe[WRITE], &crocodile, sizeof(Sprite));
    }
}
