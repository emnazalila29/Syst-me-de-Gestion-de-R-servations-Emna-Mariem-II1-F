# ROOMLY — Système complet de gestion de réservations

Projet C avec interface HTML/CSS/JavaScript.

## Lancer le programme C
Prérequis: GCC installé (MinGW sur Windows, GCC Linux/macOS).
Dans VS Code, ouvrir le dossier du projet et le terminal:
```bash
gcc reservation.c -o reservation
```
Windows:
```bash
reservation.exe
```
Linux/macOS:
```bash
./reservation
```
Le programme console permet: ajouter/afficher les salles, créer réservation avec contrôle des conflits et capacité, afficher/annuler réservation, modifier les tarifs, générer facture dans `factures.txt`, statistiques, sauvegarder/charger `salles.csv` et `reservations.csv`.

## Lancer l'interface
Ouvrir `web/index.html` avec Chrome/Edge. Le formulaire est interactif:
- nom client, salle, date, nombre de personnes, début/fin
- estimation dynamique
- validation capacité et chevauchement
- confirmation et liste de réservations
- annulation, ajout de salle, statistiques, export CSV et facture téléchargeable

**Note importante:** la version web stocke ses données dans le `localStorage` du navigateur et est une démo fonctionnelle front-end. Elle n'envoie pas les réservations au programme C. Le C est le système console autonome, comme demandé par l'énoncé. Pour partager une même base entre la web et C, il faudrait un backend/API en C (extension possible).

## Organisation
- `reservation.c`: application C complète
- `web/index.html`: interface et formulaire
- `web/style.css`: design responsive
- `web/app.js`: interactions navigateur
- `README.md`: instructions
