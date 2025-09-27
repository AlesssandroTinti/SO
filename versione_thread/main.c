#include "main.h"

int main() {
    // Inizializzazione variabili
    int i, update_match;
    ThreadArguments args; // Struttura dati per il thread argument delle funzioni  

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
        args.globals.score = 0;
        args.globals.closed_dens = 0;
        args.globals.lives = MAX_LIVES;
        for (i = 0; i < NUM_DENS; i++) {
            args.globals.den_status[i] = OPEN;
        }

        // Inizializzazione del buffer principale e dei due ausiliari
        initBuffer(&args);
        
        // Ciclo per il ripristino della manche e dell'ambiente di gioco 
        do { 
            // Ripristino dei buffer ad ogni ciclo
            clearBuffer(&args);
            // Aggiornamento ad ogni ciclo dei flag 
            args.globals.pause = false;
            args.globals.stopThreads = false;

            // Reinizializzazione del numero di threads
            args.globals.numThreads = 0;

            // Creazione dei thread per i Coccodrilli 
            pthread_t crocodileThreads[NUM_CROCODILES];
            for (i = 0; i < NUM_CROCODILES; i++) {
                pthread_create(&crocodileThreads[i], NULL, crocodileThread, (void *)&args);
                // Aggiornamento del vettore contenente i threads e del contatore 
                args.globals.threads[args.globals.numThreads++] = crocodileThreads[i];
            }

            // Creazione del thread per la gestione dei proiettili
            pthread_t bulletThreads;
            pthread_create(&bulletThreads, NULL, bulletThread, (void *)&args);
            args.globals.threads[args.globals.numThreads++] = bulletThreads;

            // Creazione del thread per la gestione dell'input
            pthread_t inputThreads;
            pthread_create(&inputThreads, NULL, inputThread, (void *)&args);
            args.globals.threads[args.globals.numThreads++] = inputThreads;

            // Ciclo di aggiornamento degli oggetti
            update_match = objectsUpdate(&args);

            // Pulizia dello schermo prima della stampa finale della manche
            clear();

            // Switch-Case per la gestione del valore di ritorno del ciclo principale 
            switch (update_match) {
                case DEFEAT:
                    // Visualizzazione schermata in caso di sconfitta 
                    mvprintw(MAX_Y/2, MAX_X/2, "    GAME OVER     ");
                    mvprintw((MAX_Y/2) + 3, MAX_X/2, "  PUNTEGGIO: %d  ", args.globals.score);
                    break;

                case VICTORY:
                    // Visualizzazione schermata in caso di vittoria
                    mvprintw(MAX_Y/2, MAX_X/2, "    VITTORIA!     ");
                    mvprintw((MAX_Y/2) + 3, MAX_X/2, "  PUNTEGGIO: %d  ", args.globals.score);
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

            // Terminazione dei thread prima di ripristinare la manche
            for (i = 0; i < args.globals.numThreads; i++) {
                pthread_cancel(args.globals.threads[i]);
            }
            
            // Terminazione dei thread attivi mediante flag globale di stop
            args.globals.stopThreads = true;
            usleep(200000);
            
        // Ripetizione della manche finché non è conclusa la partita
        } while (update_match != DEFEAT && update_match != VICTORY && update_match != QUIT); 

        // Aggiornamento della classifica
        updateScoreboard(&args.globals.score);

        // Distruzione dei buffer alla fine della partita
        destroyBuffer(&args);
    }

    // Terminazione della libreria 
    endwin();
    return 0;
}
