#include "main.h"

int main() {
    // Inizializzazione variabili
    int i, bullet_id, update_match;
    pid_t pid, bullets_pgid; // Pid per generazione processi e pid group per la gestione dei proiettili
    Globals globals; // Struttura dati per i dati globali    

    // Funzioni per l'ambiente grafico e il seed casuale
    srand(time(NULL)); // Generazione del seed casuale 
    initscr(); // Inizializzazione l'ambiente grafico
    noecho(); // Viene disabilitata la visualizzazione dei tasti premuti
    curs_set(false); // Viene nascosto il cursore
    keypad(stdscr, true); // Vengono abilitati i tasti funzione
    start_color(); // Viene abilitato l'uso dei colori

    // Controllo dimensioni schermo di gioco
    warningScreenDimesion(); 

    // Ciclo del menu e della partita
    while (menu() != EXIT) {
        // Inizializzazione della struttura dati Globals
        globals.score = 0;
        globals.closed_dens = 0;
        globals.lives = MAX_LIVES;
        globals.pause = false;
        globals.input = 0;  // Pid del processo che gestisce l'input utente
        globals.bullets_pgid = 0; 
        globals.numProcesses = 0;
        for (i = 0; i < NUM_DENS; i++) {
            globals.den_status[i] = OPEN;
        }

        Pipes pipes;
        
        // Ciclo per il ripristino della manche e dell'ambiente di gioco 
        do {
            // Reinizializzazione delle pipes ad ogni ciclo
            pipes = createPipes();

            // Reinizializzazione del numero di processi e dell'id dei proiettili
            globals.numProcesses = 0;
            bullet_id = -1;

            // Creazione dei processi per i Coccodrilli 
            for (i = 0; i < NUM_CROCODILES; i++) {
                pid = fork();

                if (pid < 0) {
                    perror("Errore creazione processo veicolo");
                    _exit(-2);

                } else if (pid == 0) {
                    // Chiussura di tutte le pipes non utilizzate da questo processo
                    close(pipes.main_pipe[READ]);
                    close(pipes.crocodiles_pipe[i][WRITE]);

                    for (int j = 0; j < NUM_CROCODILES; j++) {
                        if (j != i) {
                            close(pipes.crocodiles_pipe[j][READ]);
                            close(pipes.crocodiles_pipe[j][WRITE]);
                        }
                    }
                    // Chiamata alla funzione per la gestione dei Coccodrilli
                    crocodileFunction(i, pipes.crocodiles_pipe[i], pipes.main_pipe, &globals);
                    exit(0);
                }

                // Aggiornamento del vettore relativo ai pid e del contatore
                globals.processes[globals.numProcesses] = pid;
                globals.numProcesses++;
            }

            // Creazione del processo proiettile
            pid = fork();

            if (pid < 0) {
                perror("Errore creazione processo proiettile");
                _exit(-2);
            } else if (pid == 0) {
                Sprite buffer;
                // Viene impostato il gruppo di processi per i proiettili per tenerne traccia
                setpgid(0, 0);  
                close(pipes.bullets_pipe[WRITE]);
                close(pipes.main_pipe[READ]);

                for (int j = 0; j < NUM_CROCODILES; j++) {
                    close(pipes.crocodiles_pipe[j][READ]);
                    close(pipes.crocodiles_pipe[j][WRITE]);
                }
                
                while (true) {
                    // Lettura dei dati dalla pipe per creare nuovi proiettili
                    read(pipes.bullets_pipe[READ], &buffer, sizeof(Sprite));

                    if (buffer.object_type != OBJ_CROCODILE_BULLET &&
                        buffer.object_type != OBJ_FROG_BULLET) {
                        bullet_id++;
                        pid = fork();

                        if (pid < 0) {
                            perror("Errore creazione processo proiettile");
                            _exit(-2);
                        } else if (pid == 0) {
                            // Aggiunta del proiettile al gruppo precedentemente impostato
                            setpgid(0, getppid());  
                            close(pipes.main_pipe[READ]);

                            // Chiamata alla funzione per la gestione dei Proiettili
                            bulletFunction(pipes.main_pipe, buffer, bullet_id);
                            exit(0);
                        }
                    }
                }
            }

            // Il processo manager diventa il leader del gruppo
            setpgid(pid, pid); 
            globals.bullets_pgid = pid; 

            // Creazione del processo rana
            pid = fork();

            if (pid < 0) {
                perror("Errore creazione processo input");
                _exit(-2);
            } else if (pid == 0) {
                close(pipes.main_pipe[READ]);
                close(pipes.bullets_pipe[READ]);
                close(pipes.bullets_pipe[WRITE]);
                
                for (int j = 0; j < NUM_CROCODILES; j++) {
                    close(pipes.crocodiles_pipe[j][READ]);
                    close(pipes.crocodiles_pipe[j][WRITE]);
                }

                // Chiamata alla funzione per la gestione dei tasti input da tastiera 
                inputFunction(pipes.main_pipe);
                exit(0);
            }

            globals.input = pid; // Salvataggio del pid input separatamente
            globals.processes[globals.numProcesses] = pid;
            globals.numProcesses++;

            // Ciclo di aggiornamento degli oggetti
            update_match = objectsUpdate(&pipes, &globals);

            clear();

            // Switch-Case per la gestione del valore di ritorno del ciclo principale 
            switch (update_match) {
                case DEFEAT:
                    // Visualizzazione schermata in caso di sconfitta 
                    mvprintw(MAX_Y/2, MAX_X/2, "    GAME OVER     ");
                    mvprintw((MAX_Y/2) + 3, MAX_X/2, "  PUNTEGGIO: %d  ", globals.score);
                    break;

                case VICTORY:
                    // Visualizzazione schermata in caso di vittoria
                    mvprintw(MAX_Y/2, MAX_X/2, "    VITTORIA!     ");
                    mvprintw((MAX_Y/2) + 3, MAX_X/2, "  PUNTEGGIO: %d  ", globals.score);
                    break;

                case HIT:
                    // Visualizzazione schermata di ripristino manche persa
                    mvprintw(MAX_Y/2, MAX_X/2, " MANCHE PERSA...  ");
                    break;

                case ROUND_WON:
                    // Visualizzazione schermata di vittoria della manche
                    mvprintw(MAX_Y/2, MAX_X/2, "  MANCHE VINTA!   ");
                    break;

                default:
                    // Visualizzazione schermata di uscita dal gioco
                    mvprintw(MAX_Y/2, MAX_X/2, "USCITA IN CORSO...");
                    break;

            }

            // Aggiornamento dello schermo e attesa di un secondo
            refresh();
            sleep(1);

            // Terminazione dei processi attivi
            for (i = 0; i < globals.numProcesses; i++) {
                kill(globals.processes[i], SIGKILL);
            }
            kill(-globals.bullets_pgid, SIGKILL);  // Terminazione dei processi dei proiettili 


            // Chiusura di tutte le pipes
            close(pipes.main_pipe[READ]);
            close(pipes.main_pipe[WRITE]);
            close(pipes.bullets_pipe[READ]);
            close(pipes.bullets_pipe[WRITE]);
            for (i = 0; i < NUM_CROCODILES; i++) {
                close(pipes.crocodiles_pipe[i][READ]);
                close(pipes.crocodiles_pipe[i][WRITE]);
                free(pipes.crocodiles_pipe[i]);
                pipes.crocodiles_pipe[i] = NULL;
            }

            

        // Ripetizione della manche finché non è conclusa la partita
        } while (update_match != DEFEAT && update_match != VICTORY && update_match != QUIT); 

        // Aggiornamento della classifica
        updateScoreboard(&globals.score);
    }

    // Terminazione della libreria 
    endwin();
    return 0;
} 
