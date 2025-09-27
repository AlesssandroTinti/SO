#include "main.h"

/* 
 * Funzione per la produzione degli elementi di gioco all'interno del buffer corretto.
 * Riceve in ingresso un puntatore alla struttura dati ThreadArguments, un puntatore a void indicante l'oggetto da inserire, 
 * e un intero indicante in quale buffer andare ad inserire l'elemento appena prodotto.
 * Non restituisce nulla in output.   
*/
void produce(ThreadArguments *args, void *item, int type) {
    // Buffer circolare principale da cui legge il consumatore
    if (type == SHARED_BUFFER) { 
        pthread_mutex_lock(&args->sb.mutex);
        while ((args->sb.in + 1) % BUFFER_SIZE == args->sb.out) {
            pthread_mutex_unlock(&args->sb.mutex);
            usleep(1000);  // Si attende 1 ms prima di riprovare
            pthread_mutex_lock(&args->sb.mutex);
        }
        args->sb.buffer[args->sb.in] = *(Sprite *)item;
        args->sb.in = (args->sb.in + 1) % BUFFER_SIZE;
        args->sb.count++;
        pthread_mutex_unlock(&args->sb.mutex);

    // Buffer da cui legge i parametri il produttore dei proiettili
    } else if (type == BULLET_BUFFER) { 
        pthread_mutex_lock(&args->bb.mutex);
        while ((args->bb.in + 1) % NUM_CROCODILES == args->bb.out) {
            pthread_mutex_unlock(&args->bb.mutex);
            usleep(1000);
            pthread_mutex_lock(&args->bb.mutex);
        }
        args->bb.buffer[args->bb.in] = *(Sprite *)item;
        args->bb.in = (args->bb.in + 1) % NUM_CROCODILES;
        args->bb.count++;
        pthread_mutex_unlock(&args->bb.mutex);

    // Buffer da cui legge i parametri il produttore dei coccodrilli
    } else if (type == CROCODILE_BUFFER) { 
        pthread_mutex_lock(&args->cb.mutex);
        while ((args->cb.in + 1) % NUM_CROCODILES == args->cb.out) {
            pthread_mutex_unlock(&args->cb.mutex);
            usleep(1000);
            pthread_mutex_lock(&args->cb.mutex);
        }
        args->cb.buffer[args->cb.in] = *(Crocodiles_par *)item;
        args->cb.in = (args->cb.in + 1) % NUM_CROCODILES;
        args->cb.count++;
        pthread_mutex_unlock(&args->cb.mutex);
    }
}

/* 
 * Funzione per il consumo degli elementi di gioco dal buffer corretto.
 * Riceve in ingresso un puntatore alla struttura dati ThreadArguments,
 * e un intero indicante da quale buffer consumare un elemento.
 * Restituisce in output l'elemento.   
*/
void *consume(ThreadArguments *args, int type) {
    void *item = NULL;

    // Buffer circolare principale da cui legge il consumatore
    if (type == SHARED_BUFFER) { 
        pthread_mutex_lock(&args->sb.mutex);
        // Se ci sono dati, vengono prelevati
        if (args->sb.count > 0) { 
            item = &args->sb.buffer[args->sb.out];
            args->sb.out = (args->sb.out + 1) % BUFFER_SIZE;
            args->sb.count--;
        }
        pthread_mutex_unlock(&args->sb.mutex);
        return item;

    // Buffer da cui legge i parametri il consumatore dei proiettili
    } else if (type == BULLET_BUFFER) {  
        pthread_mutex_lock(&args->bb.mutex);
        if (args->bb.count > 0) {
            item = &args->bb.buffer[args->bb.out];
            args->bb.out = (args->bb.out + 1) % NUM_CROCODILES;
            args->bb.count--;
        }
        pthread_mutex_unlock(&args->bb.mutex);
        return item;

    // Buffer da cui legge i parametri il consumatore dei coccodrilli
    } else if (type == CROCODILE_BUFFER) {  
        pthread_mutex_lock(&args->cb.mutex);
        if (args->cb.count > 0) {
            item = &args->cb.buffer[args->cb.out];
            args->cb.out = (args->cb.out + 1) % NUM_CROCODILES;
            args->cb.count--;
        }
        pthread_mutex_unlock(&args->cb.mutex);
        return item;
    }

    // Se il buffer è vuoto, viene restituito NULL immediatamente
    return NULL; 
}

/* 
 * Funzione principale del gioco, che si occupa dell'aggiornamento, stampa e collisioni degli oggetti di scena.
 * Riceve in ingresso un puntatore alla struttura dati ThreadArguments.
 * Restituisce in output un valore intero rappresentante l'esito della manche/partita.   
*/
int objectsUpdate(ThreadArguments *args) {
    int i, counter_ms = 0, frog_on_crocodile = FROG_NOT_ON_CROCODILE, hit = NOT_HIT;
    Sprite* buffer, *bullet, sprite_temp;
    Objects objects;

    // Inizializzazione lista proiettili
    objects.bullets.count = 0;
    objects.bullets.front = NULL;

    // Creazione grafica
    Screens screens = screenCreate();
    
    // Creazione dei flussi di gioco per i coccodrilli
    Crocodiles_management crocodiles_management = flowsQueueCreate();

    // Inizializzazione degli oggetti Vita, Tane, Rana e Punteggio
    objectsInitialization(&objects, screens, args);

    while (!args->globals.stopThreads) {
        // Gestione della pausa di gioco
        if (args->globals.pause) {
            pthread_mutex_lock(&args->pause_mutex);
            while (args->globals.pause) {
                mvprintw(1, 15, "Gioco in pausa. Premi 'P' per continuare."); // Stampa messaggio di pausa
                refresh();
                pthread_cond_wait(&args->pause_cond, &args->pause_mutex);
            }
            mvprintw(1, 15, "                                         ");  // Rimozione messaggio di pausa
            
            refresh();
            pthread_mutex_unlock(&args->pause_mutex);
        }
        
        
        napms(10);
        counter_ms += 10;

        // Aggiornamento ogni 1000 millisecondi
        if (counter_ms >= 1000) {
            counter_ms = 0;
            decreaseFlowsWait(&crocodiles_management); // Controllo delle attese dei singoli flussi 
            objects.time.input--; // Decremento del tempo di gioco
            screenUpdate(objects.time, screens); 
            if (objects.time.input == 0) {
                args->globals.lives--; // Decremento delle vite se il contatore arriva a zero 
                if (args->globals.lives < 1) { 
                    return DEFEAT; // Viene restituita la sconfitta in caso non si abbiano più vite
                } else {
                    return HIT; // Viene restituita la manche persa altrimenti
                }
            }
            
            // Incremento del punteggio con il passare del tempo 
            args->globals.score += TIME_BONUS; 
            objects.score.input = args->globals.score; 
            screenUpdate(objects.score, screens); 
        }

        // Lettura dal buffer principale 
        buffer = (Sprite *)consume(args, SHARED_BUFFER);
        if (buffer != NULL) {
            switch (buffer->object_type) {
                // Tasti di gioco 
                case OBJ_BUTTON:
                    switch (buffer->input) {
                        case UP:
                            if (objects.frog.pos.y > 4) objects.frog.pos.y -= 2;
                            break;
                        case DOWN:
                            if (objects.frog.pos.y < Y_START) objects.frog.pos.y += 2;
                            break;
                        case LEFT:
                            if (objects.frog.pos.x > 2) objects.frog.pos.x -= 3;
                            break;
                        case RIGHT:
                            if (objects.frog.pos.x < MAX_X - 7) objects.frog.pos.x += 3;
                            break;
                        case SPACE:
                            // L'input ricevuto dal consumatore principale viene inviato al produttore dei proiettili
                            produce(args, &objects.frog, BULLET_BUFFER);
                            break;
                        case PAUSE:
                            continue;
                        case QUIT:
                            return QUIT;
                            break;
                        case CROCODILE_INPUT:
                            // L'input ricevuto dal consumatore principale viene inviato al produttore dei proiettili
                            produce(args, buffer, BULLET_BUFFER);
                            break;
                    }

                    // Movimento della rana 
                    if (buffer->input != SPACE && buffer->input != CROCODILE_INPUT &&
                        buffer->input != PAUSE && buffer->input != QUIT) {
                        screenUpdate(objects.frog, screens);
                        objects.frog.old_pos.x = objects.frog.pos.x;
                        objects.frog.old_pos.y = objects.frog.pos.y;
                    }
                    break;

                // Coccodrilli
                case OBJ_CROCODILE:
                    objects.crocodiles[buffer->object_number] = *buffer;
                    screenUpdate(objects.crocodiles[buffer->object_number], screens);
                    // Viene controllato se il coccodrillo deve essere reinserito nella coda del suo flusso
                    crocodilesCheck(&crocodiles_management, &objects, buffer->object_number);
                    // Viene gestito il movimento del coccodrillo con la rana sopra di esso
                    frogOnCrocodileMovement(&objects, screens, buffer->object_number, frog_on_crocodile);
                    break;

                // Proiettili
                case OBJ_CROCODILE_BULLET:
                case OBJ_FROG_BULLET:
                    bullet = searchBullet(&objects.bullets, buffer->object_number); // Ricerca del proiettile
                    if (bullet == NULL) {
                        bullet = addBullet(&objects.bullets, *buffer); // Aggiunta alla lista se non presente
                    } else {
                        // Aggiornamento della posizione se già presente 
                        bullet->pos.x = buffer->pos.x;
                        bullet->pos.y = buffer->pos.y;
                        bullet->old_pos.x = buffer->old_pos.x;
                        bullet->old_pos.y = buffer->old_pos.y;
                    }
                    screenUpdate(*bullet, screens);
                    break;
                default:
                    break;
            }
        }

        // Viene controllato ciclicamente se la rana è sopra ad un coccodrillo
        frogOnCrocodileCheck(&objects, &frog_on_crocodile);

        // Gestione dei singoli flussi (per far eventualmente reinserire i coccodrilli)
        flowsCheck(&crocodiles_management, args);

        // Controllo delle collisioni 
        hit = collisions(&objects, frog_on_crocodile, screens, args);

        // Analisi di tutte le casistiche differenti da NOT_HIT
        if (hit != NOT_HIT) {
            // Caso di manche vinta
            if (hit == ROUND_WON) {
                args->globals.score += DEN_BONUS;
                args->globals.closed_dens++;

                // Caso di partita vinta
                if (args->globals.closed_dens == NUM_DENS) {
                    hit = VICTORY;
                }   
            } else {
                // Caso di manche persa
                args->globals.lives--;
                args->globals.score += DEATH_MALUS;

                // Caso di partita persa
                if (args->globals.lives < 1) {
                    hit = DEFEAT;
                }
            }

            // Si esce eventualmente dal ciclo 
            return hit;
        }
    }
    pthread_exit(NULL);
}

/* 
 * Funzione grafica del gioco, che si occupa dell'aggiornamento grafico degli oggetti di scena.
 * Riceve in ingresso una struttura dati Buffer, per la gestione dell'oggetto da aggiornare,  
 * e una struttura dati Screens, per la stampa nella corretta sottofinestra di gioco.
 * Non restituisce nulla in output.   
*/
void screenUpdate(Sprite buffer, Screens screens) {
    int screen_y, old_screen_y;
    WINDOW *which_screen, *which_screen_old;

    // Indica la sottofinestra attuale (coordinata y) in cui si trova l'oggetto 
    screen_y = whichScreen(buffer.pos.y, screens, &which_screen);

    // Indica la vecchia sottofinestra in cui si trovava l'oggetto
    old_screen_y = whichScreen(buffer.old_pos.y, screens, &which_screen_old);

    switch (buffer.object_type) {
        case OBJ_FROG:
            // Vengono cancellati i caratteri relativi alla vecchia posizione 
            mvwprintw(which_screen_old, old_screen_y, buffer.old_pos.x, FROG_SPRITE_BLANK);
            mvwprintw(which_screen_old, old_screen_y + 1, buffer.old_pos.x, FROG_SPRITE_BLANK);

            // Aggiornamento nella nuova posizione 
            mvwprintw(which_screen, screen_y, buffer.pos.x, FROG_SPRITE_1);
            mvwprintw(which_screen, screen_y + 1, buffer.pos.x, FROG_SPRITE_2);

            // Refresh delle sottofinestre interessate
            wrefresh(which_screen);
            wrefresh(which_screen_old);
            break;

        case OBJ_CROCODILE:
            // Cancellazione della parte vecchia visibile del coccodrillo
            if (buffer.old_pos.x + CROCODILE_WIDTH > 0 && buffer.old_pos.x < MAX_X) {
                for (int i = 0; i < CROCODILE_WIDTH; i++) {
                    if (buffer.old_pos.x + i >= 0 && buffer.old_pos.x + i < MAX_X) {
                        mvwaddch(which_screen_old, old_screen_y, buffer.old_pos.x + i, ' ');
                        mvwaddch(which_screen_old, old_screen_y + 1, buffer.old_pos.x + i, ' ');
                    }
                }
                wrefresh(which_screen_old);
            }

            // Viene completamente disegnato il coccodrillo  e vengono rimossi i caratteri ai bordi
            if (buffer.pos.y != Y_OFFSCREEN_LIMIT) {
                for (int i = 0; i < CROCODILE_WIDTH; i++) {
                    // Viene disegnato il carattere solo se è visibile nello schermo
                    if (buffer.pos.x + i >= 0 && buffer.pos.x < buffer.old_pos.x) {
                        mvwaddch(which_screen, screen_y, buffer.pos.x + i, CROCODILE_SPRITE_L[i]);
                        mvwaddch(which_screen, screen_y + 1, buffer.pos.x + i, CROCODILE_SPRITE_BOTTOM[i]);
                    } else if (buffer.pos.x + i < MAX_X && buffer.pos.x > buffer.old_pos.x) {
                        mvwaddch(which_screen, screen_y, buffer.pos.x + i, CROCODILE_SPRITE_R[i]);
                        mvwaddch(which_screen, screen_y + 1, buffer.pos.x + i, CROCODILE_SPRITE_BOTTOM[i]);
                    }
                }

                // Rimozione dei caratteri usciti dal bordo sinistro
                if (buffer.pos.x == 0) {
                    for (int i = buffer.pos.x; i < 0 && i < CROCODILE_WIDTH; i++) {
                        mvwaddch(which_screen, screen_y, i + CROCODILE_WIDTH, ' ');
                        mvwaddch(which_screen, screen_y + 1, i + CROCODILE_WIDTH, ' ');
                    }
                }

                // Rimozione dei caratteri usciti dal bordo destro
                if (buffer.pos.x + CROCODILE_WIDTH == MAX_X) {
                    for (int i = MAX_X; i < buffer.pos.x + CROCODILE_WIDTH; i++) {
                        mvwaddch(which_screen, screen_y, i, ' ');
                        mvwaddch(which_screen, screen_y + 1, i, ' ');
                    }
                }

                wrefresh(which_screen);
            }
            break;

        case OBJ_CROCODILE_BULLET:
        case OBJ_FROG_BULLET:
            mvwprintw(which_screen_old, old_screen_y, buffer.old_pos.x, BULLET_SPRITE_BLANK);
            wrefresh(which_screen_old);

            if (buffer.pos.y != Y_OFFSCREEN_LIMIT) {
                // Viene verificato se il proiettile è ancora nell'area di gioco
                if ((buffer.pos.x < MAX_X && buffer.pos.x > buffer.old_pos.x) || 
                    (buffer.pos.x >= 0 && buffer.pos.x < buffer.old_pos.x)) {
                    // Aggiornamento del proiettile nella nuova posizione
                    mvwprintw(which_screen, screen_y, buffer.pos.x, BULLET_SPRITE);
                    wrefresh(which_screen);
                } else {
                    // Se il proiettile è fuori dall'area di gioco, vengono cancellati eventuali residui
                    mvwprintw(which_screen, screen_y, buffer.pos.x, BULLET_SPRITE_BLANK);
                    wrefresh(which_screen);
                }
            }
            break;        

        case OBJ_LIVES:
            mvwprintw(which_screen, screen_y, 43, "           ", buffer.input);
            mvwprintw(which_screen, screen_y, 43, "Vite: %d", buffer.input);
            wrefresh(which_screen);
            break;

        case OBJ_TIME:
            mvwprintw(which_screen, screen_y, 1, "                      ", buffer.input);
            mvwprintw(which_screen, screen_y, 1, "Tempo rimanente: %d", buffer.input);
            wrefresh(which_screen);
            break;

        case OBJ_DEN:
            if (buffer.input == OPEN) {
                mvwprintw(which_screen, screen_y, buffer.pos.x, DEN_SPRITE_OPEN_TOP);
                mvwprintw(which_screen, screen_y + 1, buffer.pos.x, DEN_SPRITE_OPEN_BOTTOM);
            } else {
                mvwprintw(which_screen, screen_y, buffer.pos.x, DEN_SPRITE_CLOSED);
                mvwprintw(which_screen, screen_y + 1, buffer.pos.x, DEN_SPRITE_CLOSED);
            }
            wrefresh(which_screen);
            break;

        case OBJ_SCORE:
            mvwprintw(which_screen, screen_y, 1, "                ", buffer.input);
            mvwprintw(which_screen, screen_y, 1, "Punteggio: %d", buffer.input);
            wrefresh(which_screen);
            break;
            
        default:
            break;
    }
}

/* 
 * Funzione che si occupa delle collisioni  tra i vari elementi dinamici del gioco.
 * Riceve in ingresso i seguenti parametri: 
 * - un puntatore ad una struttura dati Objects 
 * - una variabile intera rappresentante lo stato "rana sul coccodrillo"
 * - una struttura dati Screens 
 * - un puntatore ad una struttura dati ThreadArgument
 * Restituisce in output un valore intero indicante se c'è stata o meno una collisione.
*/
int collisions(Objects *objects, int frog_on_crocodile, Screens screens, ThreadArguments *args) {
    int i, frog_on_den = -1;

    List_node *current, *temp_node;

    // Controllo collisioni della rana con le tane 
    if (objects->frog.pos.y < TITLE + DENS) {
        for (i = 0; i < NUM_DENS; i++) {
            if (objects->frog.pos.y == objects->dens[i].pos.y &&
                objects->frog.pos.x >= objects->dens[i].pos.x + 1 &&
                objects->frog.pos.x + 2 <= objects->dens[i].pos.x + 5) {
                
                if (args->globals.den_status[i] == CLOSED) {
                    return HIT; // Tana già chiusa --> (rana muore)
                }

                args->globals.den_status[i] = CLOSED;
                return ROUND_WON; // Tana chiusa correttamente
            }
        }
        if (frog_on_den == -1) {
            return HIT; // Contatto con la parete delle tane 
        }
    } else if (objects->frog.pos.y < TITLE + DENS + UPPER_SIDE) {
        // La rana non subisce collisioni all'interno della sponda alta
    } else if (objects->frog.pos.y < TITLE + DENS + UPPER_SIDE + RIVER) { 
        // Controllo collisione della rana con il fiume
        if (frog_on_crocodile == FROG_NOT_ON_CROCODILE) {
            return HIT; // La rana cade nel fiume --> (rana muore)
        }
    }

    // Controllo collisione dei proiettili
    current = objects->bullets.front;
    while (current != NULL) {
        // Controllo collisione dei proiettili con la rana
        if (current->data->object_type == OBJ_CROCODILE_BULLET) {
            if (current->data->pos.y == objects->frog.pos.y &&
                (current->data->pos.x == objects->frog.pos.x || 
                 current->data->pos.x == objects->frog.pos.x + 2)) {
                return HIT; // La rana viene colpita --> (rana muore)
            }
        }

        // Collisioni tra proiettili di diverso tipo
        temp_node = current->link;
        while (temp_node != NULL) {
            if (temp_node->data->object_type != current->data->object_type) {
                if (current->data->pos.x == temp_node->data->pos.x &&
                    current->data->pos.y == temp_node->data->pos.y) {
                        
                    // Termina entrambi i proiettili
                    killBullet(&objects->bullets, screens, *current->data);
                    killBullet(&objects->bullets, screens, *temp_node->data);

                    // Viene restituito NOT_HIT e aggiornato il ciclo principale
                    return NOT_HIT;
                }
            }
            temp_node = temp_node->link;
        }

        // Viene controllato il proiettile successivo
        current = current->link;
    }

    return NOT_HIT;
}
