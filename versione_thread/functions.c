#include "main.h"

/* 
 * Funzione per la gestione dei movimenti degli oggetti coccodrillo e proiettili.
 * Riceve in ingresso un intero rappresentante la velocita' dell'oggetto, 
 * e puntatore a void rappresentante il ThreadArgument.
 * Non restituisce nulla in uscita. 
*/
void objectMovement(int speed, ThreadArguments *args) {
    int elapsed = 0;
    while (elapsed < speed) {
        if (args->globals.pause) {
            pthread_mutex_lock(&args->pause_mutex);
            while (args->globals.pause) {
                pthread_cond_wait(&args->pause_cond, &args->pause_mutex);
            }
            pthread_mutex_unlock(&args->pause_mutex);
        }
        // Attesa per non bloccare il sistema
        usleep(100000);  
        elapsed += 100000;
    }
}

/* 
 * Funzione per la gestione dei tasti input.
 * Riceve in ingresso un puntatore a void rappresentante il ThreadArgument.
 * Al termine della funzione viene restituito NULL in uscita.  
*/
void* inputThread(void *arg) {
    ThreadArguments *args = (ThreadArguments *)arg;
    Sprite button;
    int selected_button, repeat = CONTINUE;
    button.object_type = OBJ_BUTTON;

    // getch() attende 100 secondi prima di bloccarsi, restituendo ERR in caso non ci sia input
    timeout(100000);

    while (!args->globals.stopThreads) {
        selected_button = getch();
        if (selected_button == ERR) {
            continue;  // Nessun input → salta al prossimo ciclo
        }

        repeat = CONTINUE;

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
            case 32:  // Barra spaziatrice
                button.input = SPACE;
                break;
            case 'q':
                button.input = QUIT;
                break;
            case 'p':
                pthread_mutex_lock(&args->pause_mutex);
                args->globals.pause = !args->globals.pause;
                if (!args->globals.pause) {
                    pthread_cond_broadcast(&args->pause_cond);  // Risveglia tutti i thread in attesa
                }
                pthread_mutex_unlock(&args->pause_mutex);
                button.input = PAUSE;
                break;
            default:
                repeat = REPEAT;
                break;
        }

        if (repeat != REPEAT && !args->globals.pause) {
            produce(args, &button, SHARED_BUFFER);
        }

        usleep(5000);  // Piccola pausa per ridurre il consumo di CPU
    }

    pthread_exit(NULL);
    return NULL;
}

/* 
 * Funzione per la gestione del movimento dei proiettili.
 * Riceve in ingresso un puntatore a void rappresentante contenente il thread argument,
 * e la Sprite del proiettile di cui dev'essere gestito il movimento.
 * Al termine della funzione viene restituito NULL in uscita.  
*/
void* bulletMovement(void *arg) {
    BulletArgs *bulletArgs = (BulletArgs *)arg;
    Sprite *bullet = &bulletArgs->bullet;
    ThreadArguments *args = bulletArgs->args;

    // Viene assegnato l'ID del thread al proiettile e al suo numero d'oggetto di riferimento
    bullet->id = pthread_self();  
    bullet->object_number = (int)pthread_self();

    while (bullet->pos.x >= 0 && bullet->pos.x <= MAX_X) {
        if (args->globals.pause) {
            pthread_mutex_lock(&args->pause_mutex);
            while (args->globals.pause) {
                pthread_cond_wait(&args->pause_cond, &args->pause_mutex);
            }
            pthread_mutex_unlock(&args->pause_mutex);
        }

        bullet->pos.x += bullet->direction;
        produce(args, bullet, SHARED_BUFFER);
        bullet->old_pos.x = bullet->pos.x;
        bullet->old_pos.y = bullet->pos.y;
        objectMovement(200000, args);
    }

    // Non appena il proiettile esce dallo schermo, viene terminato il suo thread 
    pthread_exit(NULL);
    free(bulletArgs);  // Viene liberata la memoria allocata per la struttura
}

/* 
 * Funzione per la gestione dei vari tipi di proiettile e loro movimento nello schermo di gioco.
 * Riceve in ingresso un puntatore a void rappresentante il ThreadArgument.
 * Al termine della funzione viene restituito NULL in uscita.  
*/
void* bulletThread(void *arg) {
    ThreadArguments *args = (ThreadArguments *)arg;
    Sprite *buffer;

    while (!args->globals.stopThreads) {
        if (args->globals.pause) {
            pthread_mutex_lock(&args->pause_mutex);
            while (args->globals.pause) {
                pthread_cond_wait(&args->pause_cond, &args->pause_mutex);
            }
            pthread_mutex_unlock(&args->pause_mutex);
        }
        
        // Riceve un proiettile dal buffer condiviso
        buffer = (Sprite *)consume(args, BULLET_BUFFER);
        if (buffer == NULL) {
            continue;
        }

        // Se il proiettile è della rana, crea due thread (uno per destra e uno per sinistra)
        if (buffer->input == FROG_BULLET) {
            // **Creazione del proiettile destro**
            pthread_t rightBulletThread;
            BulletArgs *bullet_right_args = malloc(sizeof(BulletArgs));
            bullet_right_args->args = args;
            bullet_right_args->bullet.pos.x = buffer->pos.x + 2;
            bullet_right_args->bullet.pos.y = buffer->pos.y;
            bullet_right_args->bullet.old_pos.x = X_OFFSCREEN_LIMIT;
            bullet_right_args->bullet.old_pos.y = Y_OFFSCREEN_LIMIT;
            bullet_right_args->bullet.direction = LEFT_TO_RIGHT;
            bullet_right_args->bullet.object_type = OBJ_FROG_BULLET;

            pthread_create(&rightBulletThread, NULL, bulletMovement, (void *)bullet_right_args);
            args->globals.threads[args->globals.numThreads++] = rightBulletThread;

            // **Creazione del proiettile sinistro**
            pthread_t leftBulletThread;
            BulletArgs *bullet_left_args = malloc(sizeof(BulletArgs));
            bullet_left_args->args = args;
            bullet_left_args->bullet.pos.x = buffer->pos.x;  // Evita sovrascrittura della rana
            bullet_left_args->bullet.pos.y = buffer->pos.y;
            bullet_left_args->bullet.old_pos.x = X_OFFSCREEN_LIMIT;
            bullet_left_args->bullet.old_pos.y = Y_OFFSCREEN_LIMIT;
            bullet_left_args->bullet.direction = RIGHT_TO_LEFT;
            bullet_left_args->bullet.object_type = OBJ_FROG_BULLET;

            pthread_create(&leftBulletThread, NULL, bulletMovement, (void *)bullet_left_args);
            args->globals.threads[args->globals.numThreads++] = leftBulletThread;
        } 
        // **Se è un proiettile di un coccodrillo, lo gestisce un solo thread**
        else {
            pthread_t bulletThread;
            BulletArgs *bullet_args = malloc(sizeof(BulletArgs));
            bullet_args->args = args;
            bullet_args->bullet.pos.x = buffer->pos.x;
            bullet_args->bullet.pos.y = buffer->pos.y;
            bullet_args->bullet.old_pos.x = X_OFFSCREEN_LIMIT;
            bullet_args->bullet.old_pos.y = Y_OFFSCREEN_LIMIT;
            bullet_args->bullet.direction = buffer->direction;
            bullet_args->bullet.object_type = OBJ_CROCODILE_BULLET;
            pthread_create(&bulletThread, NULL, bulletMovement, (void *)bullet_args);
            args->globals.threads[args->globals.numThreads++] = bulletThread;
        }
    }

    pthread_exit(NULL);
}

/* 
 * Funzione per la gestione dei coccodrilli e loro movimento nello schermo di gioco.
 * Riceve in ingresso un puntatore a void rappresentante il ThreadArgument.
 * Al termine della funzione viene restituito NULL in uscita.   
*/
void* crocodileThread(void *arg) {
    ThreadArguments *args = (ThreadArguments *)arg;
    Sprite crocodile;
    Sprite *bullet = malloc(sizeof(Sprite));
    Crocodiles_par *parameters;

    int end = 0, delay = 0;
    srand(time(NULL));

    // Cooldown per evitare la generazione troppo frequente
    int cooldown = MIN_COOLDOWN + rand() % (MAX_COOLDOWN - MIN_COOLDOWN + 1);

    crocodile.object_type = OBJ_CROCODILE;

    while (!args->globals.stopThreads) {
        if (args->globals.pause) {
            pthread_mutex_lock(&args->pause_mutex);
            while (args->globals.pause) {
                pthread_cond_wait(&args->pause_cond, &args->pause_mutex);
            }
            pthread_mutex_unlock(&args->pause_mutex);
        }
        
        end = 0;

        parameters = (Crocodiles_par *)consume(args, CROCODILE_BUFFER);
        if (parameters == NULL) {
            // Attesa per permettere la sincronizzazione dei coccodrilli
            sleep(2);
            continue;
        }

        crocodile.object_number = parameters->identifier;

        // Direzione e velocità del coccodrillo
        crocodile.direction = parameters->direction;
        int speed = parameters->speed * 100000;

        // Collocazione dei coccodrilli nel flusso corretto
        switch (parameters->river_flow) {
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
        if (crocodile.object_number >= NUM_FLOWS) {
            if (speed == 300000) {
                delay = CROCODILE_WIDTH + 3; 
            } else if (speed == 400000) {
                delay = 2 * CROCODILE_WIDTH; 
            } else {
                delay = 3 * CROCODILE_WIDTH; 
            }
            crocodile.pos.x = (crocodile.direction == LEFT_TO_RIGHT) ? -CROCODILE_WIDTH - delay : MAX_X - 2 + delay;
        } else {
            crocodile.pos.x = (crocodile.direction == LEFT_TO_RIGHT) ? -CROCODILE_WIDTH : MAX_X - 2;
        }

        // Aggiornamento vecchie coordinate
        crocodile.old_pos.x = X_OFFSCREEN_LIMIT;
        crocodile.old_pos.y = Y_OFFSCREEN_LIMIT;
        crocodile.input = 0;

        produce(args, &crocodile, SHARED_BUFFER);

        crocodile.old_pos.x = crocodile.pos.x;
        crocodile.old_pos.y = crocodile.pos.y;

        // Movimento del coccodrillo
        while (end == 0) {
            objectMovement(speed, args);
            crocodile.pos.x += crocodile.direction;

            if ((crocodile.direction == LEFT_TO_RIGHT && crocodile.pos.x >= MAX_X) ||
                (crocodile.direction == RIGHT_TO_LEFT && crocodile.pos.x + CROCODILE_WIDTH <= 0)) {
                end++;
            }

            produce(args, &crocodile, SHARED_BUFFER);
            crocodile.old_pos.x = crocodile.pos.x;
            crocodile.old_pos.y = crocodile.pos.y;

            if (cooldown <= 0) {
                if (rand() % 100 == 0 && crocodile.pos.x + CROCODILE_WIDTH >= 0 && crocodile.pos.x <= MAX_X) { 
                    // Inizializzazione del proiettile
                    bullet->object_type = OBJ_BUTTON;
                    bullet->input = CROCODILE_INPUT;
                    bullet->direction = crocodile.direction;
                    bullet->pos.x = (bullet->direction == LEFT_TO_RIGHT) ? crocodile.pos.x + CROCODILE_WIDTH : crocodile.pos.x;
                    bullet->pos.y = crocodile.pos.y;
                    produce(args, bullet, SHARED_BUFFER);
                    cooldown = MIN_COOLDOWN + rand() % (MAX_COOLDOWN - MIN_COOLDOWN + 1);
                }
            } else {
                cooldown--;
            }
        }

        crocodile.input = 1;
        produce(args, &crocodile, SHARED_BUFFER);
    }

    pthread_exit(NULL);
    return NULL;
}
