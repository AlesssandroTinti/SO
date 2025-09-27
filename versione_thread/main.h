// INCLUSIONI DI LIBRERIA 
#include <unistd.h>
#include <curses.h>
#include <stdlib.h>
#include <time.h>
#include <pthread.h>

// MACRO

// Dimensioni dello schermo 
#define MAX_Y 38
#define MAX_X 53

// Coordinate di partenza rana
#define X_START 24
#define Y_START 29

// Gestione del ciclo di input utente
#define REPEAT 1
#define CONTINUE 100

// Dimensioni del menu di gioco ed istruzioni
#define MENU_WIDTH 18
#define SELECTION_HEIGHT 3
#define INSTRUCTIONS_WIDTH 32
#define INSTRUCTIONS_HEIGHT 20

// Colori 
#define GREEN 1
#define BLUE 2
#define RED 3
#define BLACK 4
#define YELLOW 5

// Altezza delle sottofinestre di gioco
#define TITLE 7        
#define UPPER_SIDE 4
#define RIVER 16
#define LOWER_SIDE 2
#define DENS 2
#define INFO 6

// Caratteri del menu 
#define NUM_CHAR_START 5
#define NUM_CHAR_INSTRUCTIONS 12
#define NUM_CHAR_EXIT 4

// Opzioni del menu
#define START 0
#define INSTRUCTIONS 1
#define EXIT 2
#define NUM_OPT 3

// Oggetti di gioco
#define OBJ_FROG 0
#define OBJ_CROCODILE 1
#define OBJ_FROG_BULLET 4
#define OBJ_CROCODILE_BULLET 5
#define OBJ_BUTTON 6
#define OBJ_LIVES 7
#define OBJ_TIME 8
#define OBJ_DEN 9
#define OBJ_SCORE 10

// Input utente e coccodrilli
#define UP 0
#define DOWN 1
#define RIGHT 2
#define LEFT 3
#define SPACE 4
#define CROCODILE_INPUT 5
#define PAUSE 6
#define QUIT 7

// Flag interazione rana/coccodrillo
#define FROG_NOT_ON_CROCODILE -1

// Tipi di proiettile
#define FROG_BULLET 0
#define CROCODILE_BULLET 1

// Flussi del fiume
#define FLOW_1 0
#define FLOW_2 1
#define FLOW_3 2
#define FLOW_4 3
#define FLOW_5 4
#define FLOW_6 5
#define FLOW_7 6
#define FLOW_8 7

// Podio 
#define FIRST 0
#define SECOND 1
#define THIRD 2

// Numero degli oggetti di scena 
#define NUM_CROCODILES 16
#define NUM_FLOWS 8
#define NUM_DENS 5
#define NUM_PODIUM 3

// Parametri dello stato della partita
#define MAX_LIVES 3
#define MAX_TIME 40

// Cooldown dei proiettili dei coccodrilli
#define MIN_COOLDOWN 5
#define MAX_COOLDOWN 40 

// Velocita dei coccodrilli
#define MIN_SPEED 3
#define MAX_SPEED 5

// Esito della partita 
#define DEFEAT 0
#define VICTORY 1

// Esito della manche  
#define NOT_HIT 2
#define HIT 3
#define ROUND_WON 4

// Stato delle tane
#define OPEN 0
#define CLOSED 1

// Dimensione dei coccodrilli
#define CROCODILE_WIDTH 9

// Sprite rana
#define FROG_SPRITE_1 "0 0"
#define FROG_SPRITE_2 "_-_"
#define FROG_SPRITE_BLANK "   "

// Sprite coccodrilli
#define CROCODILE_SPRITE_L "__o------"
#define CROCODILE_SPRITE_R "------o__"
#define CROCODILE_SPRITE_BOTTOM "---------"
#define CROCODILE_SPRITE_BLANK "         "

// Sprite proiettili
#define BULLET_SPRITE "o"
#define BULLET_SPRITE_BLANK " "

// Sprite tane
#define DEN_SPRITE_OPEN_TOP "-^^^^^-"
#define DEN_SPRITE_OPEN_BOTTOM "|     |"
#define DEN_SPRITE_CLOSED "|xxxxx|"

// Generazione dei coccodrilli
#define MAX_WAIT 3
#define MIN_WAIT 2

// Esito della ricerca nella lista dei proiettili
#define NOT_FOUND 0
#define FOUND 1

// Movimento degli oggetti di scena
#define RIGHT_TO_LEFT -1
#define LEFT_TO_RIGHT 1

// Coordinate dei flussi del fiume
#define Y_FLOW_8 13
#define Y_FLOW_7 15
#define Y_FLOW_6 17
#define Y_FLOW_5 19
#define Y_FLOW_4 21
#define Y_FLOW_3 23
#define Y_FLOW_2 25
#define Y_FLOW_1 27

// Coordinate di vita, punteggio e tane
#define Y_LIVES 33
#define Y_SCORE 34
#define Y_DENS 7

// Coordiante degli oggetti fuori dallo schermo
#define Y_OFFSCREEN_LIMIT 1
#define X_OFFSCREEN_LIMIT 22

// Gestione dei punteggi
#define DEN_BONUS 100
#define TIME_BONUS 10
#define DEATH_MALUS -50

// Dimensione del buffer circolare
#define BUFFER_SIZE 40  

// Buffer di gioco 
#define SHARED_BUFFER 0  
#define CROCODILE_BUFFER 1  
#define BULLET_BUFFER 2  

// STRUTTURE DATI

// Gestione dello stato della partita, della pausa e dei threads 
typedef struct {
    int den_status[NUM_DENS];
    int closed_dens;
    int score;
    int lives;
    int numThreads;
    bool stopThreads;  
    bool pause;
    pthread_t threads[100];    
} Globals;

// Sottofinestre di gioco
typedef struct {
    WINDOW *main;
    WINDOW *dens;
    WINDOW *upperSide;
    WINDOW *river;
    WINDOW *lowerSide;
    WINDOW *info;
} Screens;

// Coordinate di gioco dell'oggetto
typedef struct {
    int x;
    int y;
} Positions;

// Caratteristiche del'oggetto di scena
typedef struct {
    int object_type;
    int object_number;
    Positions old_pos;
    Positions pos;
    int input;
    int direction; 
    pthread_t id;
} Sprite;

// Parametri dei coccodrilli
typedef struct {
    int direction;
    int river_flow;
    int identifier;
    int speed;
} Crocodiles_par;

// Nodo della coda dei coccodrilli
struct node {
    Crocodiles_par data;
    struct node* link;
};
typedef struct node Node;

// Coda dei coccodrilli
typedef struct {
    Node* front;
    Node* back;
    int count;
} Queue;

// Gestione dei coccodrilli e dei parametri relativi ai vari flussi del fiume
typedef struct {
    Queue flows_queue[NUM_FLOWS];
    Crocodiles_par parameters[NUM_CROCODILES];
    Crocodiles_par deleted_parameters;
    int flows_queue_wait[NUM_FLOWS];
    int flow_direction;
} Crocodiles_management;

// Nodo della lista dei proiettili
struct list_node {
    Sprite *data;
    struct list_node* link;
};
typedef struct list_node List_node;

// Lista dei proiettili
typedef struct {
    List_node* front;
    int count;
} Linked_list;

// Oggetti di scena del gioco
typedef struct {
    Sprite crocodiles[NUM_CROCODILES];
    Sprite dens[NUM_DENS];
    Linked_list bullets;
    Sprite frog;
    Sprite lives;
    Sprite time;
    Sprite score;
} Objects;

// Buffer circolare principale
typedef struct {
    Sprite buffer[BUFFER_SIZE];
    int in, out, count;
    pthread_mutex_t mutex;
} SharedBuffer;

// Buffer circolare dei parametri dei coccodrilli
typedef struct {
    Crocodiles_par buffer[BUFFER_SIZE];
    int in, out, count;
    pthread_mutex_t mutex;
} CrocodileBuffer;

// Buffer circolare dei parametri dei proiettili
typedef struct {
    Sprite buffer[BUFFER_SIZE];
    int in, out, count;
    pthread_mutex_t mutex;
} BulletBuffer;

// ThreadArgument da passare ai threads produttori e consumatori  
typedef struct {
    SharedBuffer sb;
    BulletBuffer bb;
    CrocodileBuffer cb;
    Globals globals; 
    pthread_mutex_t pause_mutex; 
    pthread_cond_t pause_cond;
} ThreadArguments;

// Wrapper per la funzione che gestisce il movimento dei proiettili
typedef struct {
    Sprite bullet;
    ThreadArguments *args;
} BulletArgs;

// PROCEDURE - FUNZIONI

// Gestione dello schermo e delle varie finestre/sottofinestre del menu/gioco 
void warningScreenDimesion();
Screens screenCreate();
int menu();
void instructions();
int whichScreen(int, Screens, WINDOW **);

// Inizializzazione e gestione/aggiornamento degli oggetti 
void objectsInitialization(Objects*, Screens, ThreadArguments*);
int objectsUpdate(ThreadArguments*);
void screenUpdate(Sprite, Screens);
int collisions(Objects*, int, Screens, ThreadArguments*);

// Input utente
void* inputThread(void*);

// Gestione dei coccodrilli e dei vari flussi del fiume 
void* crocodileThread(void*);
Crocodiles_management flowsQueueCreate();
void flowsCheck(Crocodiles_management*, ThreadArguments*);
void crocodilesCheck(Crocodiles_management*, Objects*, int);
void decreaseFlowsWait(Crocodiles_management*);
void pushQueue(Queue*, Crocodiles_par);
Crocodiles_par popQueue(Queue*);

// Gestione dell'interazione rana/coccodrillo
void frogOnCrocodileCheck(Objects*, int*);
void frogOnCrocodileMovement(Objects*, Screens, int, int);

// Gestione dei proiettili
void* bulletThread(void*);
void* bulletMovement(void*);
Sprite* addBullet(Linked_list*, Sprite);
int removeBullet(Linked_list*, int);
Sprite* searchBullet(Linked_list*, int);
void killBullet(Linked_list*, Screens, Sprite);

// Movimento degli oggetti
void objectMovement(int, ThreadArguments*);

// Aggiornamento della classifica
void updateScoreboard(int*);

// Gestione dei buffer
void initBuffer(ThreadArguments*);
void clearBuffer(ThreadArguments*);
void destroyBuffer(ThreadArguments*);
void produce(ThreadArguments*, void*, int);
void* consume(ThreadArguments*, int);
