#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct Demande {
    int id;
    char client[100];
    int salleId;
    char date[11];
    int debut;
    int fin;
    int personnes;

    struct Demande *suivant;

} Demande;

typedef struct {
    Demande *tete;
    Demande *queue;
} File;

void initialiserFile(File *f) {
    f->tete = NULL;
    f->queue = NULL;
}
void enfiler(File *f, Demande d) {
    Demande *nouveau = malloc(sizeof(Demande));
    if (nouveau == NULL) {
        printf("Erreur allocation memoire !\n");
        return;
    }
    *nouveau = d;
    nouveau->suivant = NULL;
    if (f->queue == NULL) {
        f->tete = nouveau;
        f->queue = nouveau;
    }
    else {
        f->queue->suivant = nouveau;
        f->queue = nouveau;
    }

    printf("Demande ajoutee a la file d'attente.\n");
}

int defiler(File *f, Demande *d) {

    if (f->tete == NULL) {
        return 0;
    }

    Demande *temp = f->tete;

    *d = *temp;

    f->tete = f->tete->suivant;

    if (f->tete == NULL) {
        f->queue = NULL;
    }

    free(temp);

    return 1;
}
void afficherFile(File f) {

    Demande *courant = f.tete;

    if (courant == NULL) {
        printf("La file d'attente est vide.\n");
        return;
    }

    printf("\n===== FILE D'ATTENTE FIFO =====\n");

    int position = 1;

    while (courant != NULL) {

        printf("%d. Client : %s\n",
               position, courant->client);

        printf("   Salle : %d\n", courant->salleId);

        printf("   Date : %s\n", courant->date);

        printf("   Horaire : %dh - %dh\n",
               courant->debut, courant->fin);

        courant = courant->suivant;
        position++;
    }
}
#define MAX_SALLES 100
#define MAX_RES 2000
#define TXT 100
#define EQUIP 180

typedef struct {
    int id;
    char nom[TXT];
    int capacite;
    double tarif;
    char equipements[EQUIP];
} Salle;

typedef struct {
    int id;
    char client[TXT];
    int salleId;
    char date[11]; /* AAAA-MM-JJ */
    int debut, fin, personnes;
    double tarifApplique, montant;
} Reservation;

Salle salles[MAX_SALLES];
Reservation reservations[MAX_RES];
int ns=0,nr=0,nextId=1;
File fileAttente;

void vider(void){
    int c;
    while((c=getchar())!='\n'&&c!=EOF){}
}
int lireInt(const char *p){
    int x;
    printf("%s",p);
    while(scanf("%d",&x)!=1){
        vider();
        printf("Valeur invalide. %s",p);
    }
    vider();
    return x;
}
double lireDouble(const char *p){
    double x;
    printf("%s",p);
    while(scanf("%lf",&x)!=1){
        vider();
        printf("Valeur invalide. %s",p);
    }
    vider();
    return x;
}
void lireTexte(const char*p,char*b,size_t n){
    printf("%s",p);
    if(fgets(b,(int)n,stdin))b[strcspn(b,"\n")]=0;
    else b[0]=0;
}
int salleIndex(int id){
    for(int i=0;i<ns;i++)if(salles[i].id==id)return i;
        return -1;
}
int dateOK(const char*d){
 if(strlen(d)!=10||d[4]!='-'||d[7]!='-')return 0;
 for(int i=0;i<10;i++)if(i!=4&&i!=7&&(d[i]<'0'||d[i]>'9'))return 0;
 int y,m,day;
 if(sscanf(d,"%4d-%2d-%2d",&y,&m,&day)!=3)return 0;
 if(m<1||m>12||day<1||day>31)return 0;
 int days[]={31,28,31,30,31,30,31,31,30,31,30,31};
 if(y%4==0)days[1]=29;
 return day<=days[m-1];
}
int conflit(int sid,const char*date,int start,int end,int skip){
 for(int i=0;i<nr;i++){
    Reservation*r=&reservations[i];
  if(r->id!=skip&&r->salleId==sid&&!strcmp(r->date,date)&&start<r->fin&&end>r->debut)return 1;
 }return 0;
}
void sauvegarder(void){
 FILE*f=fopen("salles.csv","w");
 if(f){
    for(int i=0;i<ns;i++)fprintf(f,"%d|%s|%d|%.2f|%s\n",salles[i].id,salles[i].nom,salles[i].capacite,salles[i].tarif,salles[i].equipements);
    fclose(f);
    }
    f=fopen("reservations.csv","w");
    if(f){
        for(int i=0;i<nr;i++){
            Reservation*r=&reservations[i];
            fprintf(f,"%d|%s|%d|%s|%d|%d|%d|%.2f|%.2f\n",r->id,r->client,r->salleId,r->date,r->debut,r->fin,r->personnes,r->tarifApplique,r->montant);
        }
        fclose(f);
    }
}
void charger(void){
 FILE*f=fopen("salles.csv","r");
 char line[600];
 if(f){
    while(ns<MAX_SALLES&&fgets(line,sizeof line,f)){
        Salle s;
        if(sscanf(line,"%d|%99[^|]|%d|%lf|%179[^\n]",&s.id,s.nom,&s.capacite,&s.tarif,s.equipements)>=4)salles[ns++]=s;
    }
    fclose(f);
}
 f=fopen("reservations.csv","r");
 if(f){
    while(nr<MAX_RES&&fgets(line,sizeof line,f)){
        Reservation r;
        if(sscanf(line,"%d|%99[^|]|%d|%10[^|]|%d|%d|%d|%lf|%lf",&r.id,r.client,&r.salleId,r.date,&r.debut,&r.fin,&r.personnes,&r.tarifApplique,&r.montant)==9){
            reservations[nr++]=r;
            if(r.id>=nextId)nextId=r.id+1;
        }
    }
    fclose(f);
}
}
void afficherSalles(void){
 puts("\nID  SALLE                         CAPACITE   TARIF/HEURE");
 puts("--------------------------------------------------------");
 for(int i=0;i<ns;i++)printf("%-4d%-30s%-11d%.2f DT/h\n",salles[i].id,salles[i].nom,salles[i].capacite,salles[i].tarif);
 if(!ns)puts("Aucune salle.");
}
void ajouterSalle(void){
 if(ns==MAX_SALLES){
    puts("Limite atteinte.");
    return;
}
Salle s;
 s.id=lireInt("ID salle: ");
 if(salleIndex(s.id)>=0){
    puts("ID deja existant.");
    return;
}
 lireTexte("Nom: ",s.nom,sizeof s.nom);
 for (int i = 0; i < ns; i++) {
    if (strcmp(s.nom, salles[i].nom) == 0) {
        puts("Nom deja existant.");
        return;
    }
}
 s.capacite=lireInt("Capacite: ");
 s.tarif=lireDouble("Tarif horaire DT: ");
 lireTexte("Equipements: ",s.equipements,sizeof s.equipements);
 if(s.capacite<=0||s.tarif<0){
    puts("Donnees invalides.");
    return;
}
salles[ns++]=s;
sauvegarder();
puts("Salle enregistree.");
}

void reserver(void){
 if(nr==MAX_RES){
    puts("Limite de reservations.");
    return;
}
Reservation r={0};
 lireTexte("Nom client: ",r.client,sizeof r.client);
 afficherSalles();
 r.salleId=lireInt("ID salle choisie: ");
 int si=salleIndex(r.salleId);
 if(si<0){
    puts("Salle inconnue.");
    return;
}
 lireTexte("Date (AAAA-MM-JJ): ",r.date,sizeof r.date);
 if(!dateOK(r.date)){
    puts("Date invalide.");
    return;
}
 r.debut=lireInt("Heure debut (0-23): ");
 r.fin=lireInt("Heure fin (1-24): ");
 r.personnes=lireInt("Nombre de personnes: ");
 if(r.debut<0||r.debut>23||r.fin<1||r.fin>24||r.fin<=r.debut){
    puts("Horaire invalide.");
    return;
}
 if(r.personnes<1||r.personnes>salles[si].capacite){
    puts("La salle ne peut pas accueillir ce nombre de personnes.");
    return;
}
 if(conflit(r.salleId,r.date,r.debut,r.fin,-1)){
    Demande d = {0};
    strcpy(d.client, r.client);
    d.salleId = r.salleId;
    strcpy(d.date, r.date);
    d.debut = r.debut;
    d.fin = r.fin;
    d.personnes = r.personnes;
    enfiler(&fileAttente, d);
    puts("Salle indisponible !");
    puts("Votre demande a ete ajoutee a la file d'attente FIFO.");
    return;
}
 r.id=nextId++;r.tarifApplique=salles[si].tarif;
 r.montant=(r.fin-r.debut)*r.tarifApplique;reservations[nr++]=r;
 sauvegarder();
 printf("Reservation #%d confirmee. Total: %.2f DT\n",r.id,r.montant);
}

void listeReservations(void){
 puts("\nID CLIENT                 SALLE                 DATE       HORAIRE  TOTAL");
 for(int i=0;i<nr;i++){Reservation*r=&reservations[i];int si=salleIndex(r->salleId);printf("%-3d%-22s%-22s%s  %02d-%02d  %.2f DT\n",r->id,r->client,si>=0?salles[si].nom:"?",r->date,r->debut,r->fin,r->montant);}
 if(!nr)puts("Aucune reservation.");
}

void traiterPremiereDemande(Reservation liberee) {
    if (fileAttente.tete == NULL) {
        puts("Aucune demande en attente.");
        return;
    }

    Demande *courant = fileAttente.tete;
    Demande *precedent = NULL;

    while (courant != NULL) {
        int si = salleIndex(courant->salleId);

        int memeCreneau = (courant->salleId == liberee.salleId &&
                           strcmp(courant->date, liberee.date) == 0 &&
                           courant->debut < liberee.fin &&
                           courant->fin > liberee.debut);

        if (memeCreneau &&
            si >= 0 &&
            courant->personnes <= salles[si].capacite &&
            !conflit(courant->salleId, courant->date, courant->debut, courant->fin, -1)) {

            if (nr >= MAX_RES) {
                puts("Limite de reservations atteinte.");
                return;
            }

            if (precedent == NULL) {
                fileAttente.tete = courant->suivant;
            } else {
                precedent->suivant = courant->suivant;
            }
            if (courant == fileAttente.queue) {
                fileAttente.queue = precedent;
            }

            Reservation r = {0};
            r.id = nextId++;
            strcpy(r.client, courant->client);
            r.salleId = courant->salleId;
            strcpy(r.date, courant->date);
            r.debut = courant->debut;
            r.fin = courant->fin;
            r.personnes = courant->personnes;
            r.tarifApplique = salles[si].tarif;
            r.montant = (r.fin - r.debut) * r.tarifApplique;
            reservations[nr++] = r;

            printf("Demande de %s confirmee ! Reservation #%d\n", r.client, r.id);
            free(courant);
            return;
        }

        precedent = courant;
        courant = courant->suivant;
    }

    puts("Aucune demande en attente ne correspond au creneau libere.");
}

void annuler(void) {
    int id = lireInt("ID reservation a annuler: ");
    for (int i = 0; i < nr; i++) {
        if (reservations[i].id == id) {
            Reservation liberee = reservations[i];
            for (int j = i; j < nr - 1; j++) {
                reservations[j] = reservations[j + 1];
            }
            nr--;
            puts("Reservation annulee.");
            traiterPremiereDemande(liberee);
            sauvegarder();
            return;
        }
    }

    puts("ID introuvable.");
}
void changerTarif(void){
 afficherSalles();
 int id=lireInt("ID salle: "),i=salleIndex(id);
 if(i<0){
    puts("Salle inconnue.");
    return;
}
double t=lireDouble("Nouveau tarif DT/h: ");
if(t<0){
    puts("Tarif invalide.");
    return;
}
salles[i].tarif=t;sauvegarder();
puts("Tarif actualise (reservations anciennes conservent leur prix).");
}
 
void facture(void){
 int id=lireInt("ID reservation: ");
 for(int i=0;i<nr;i++)if(reservations[i].id==id){
    Reservation*r=&reservations[i];
    int si=salleIndex(r->salleId);
    FILE*f=fopen("factures.txt","a");
    if(f){
        fprintf(f,"\n========== FACTURE ==========\nNumero: %d\nClient: %s\nSalle: %s\nDate: %s\nDuree: %d h\nTarif: %.2f DT/h\nTOTAL: %.2f DT\n=============================\n",r->id,r->client,si>=0?salles[si].nom:"?",r->date,r->fin-r->debut,r->tarifApplique,r->montant);
        fclose(f);
    }
    printf("FACTURE #%d | %s | %s | %d h | TOTAL %.2f DT\n",r->id,r->client,r->date,r->fin-r->debut,r->montant);
    puts("Facture sauvegardee dans factures.txt.");
    return;
}
puts("Reservation introuvable.");
}
void stats(void){
 double ca[MAX_SALLES]={0};
 int cnt[MAX_SALLES]={0};
 for(int i=0;i<nr;i++){
    int s=salleIndex(reservations[i].salleId);
    if(s>=0){ca[s]+=reservations[i].montant;cnt[s]++;
    }
}
 double total=0;
 int best=-1;
 puts("\nSTATISTIQUES PAR SALLE");
 for(int i=0;i<ns;i++){
    printf("%-25s | %3d reservations | %.2f DT\n",salles[i].nom,cnt[i],ca[i]);
    total+=ca[i];
    if(best<0||cnt[i]>cnt[best])best=i;
}
 printf("\nReservations totales: %d\nChiffre d'affaires: %.2f DT\n",nr,total);
 if(best>=0)printf("Salle la plus populaire: %s (%d)\n",salles[best].nom,cnt[best]);
}

