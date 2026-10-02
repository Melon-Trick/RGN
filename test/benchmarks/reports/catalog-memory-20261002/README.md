# Durée de vie des recherches de variantes CBS

PLAN-001, 2 octobre 2026, Release Windows ARM64.

Chaque variante possède une politique d'exclusion privée. Studio gardait sa capture
fine après la production du chemin et de la prévision : quatre routes par acteur
multipliaient la mémoire du terrain. La capture et l'état du solveur sont maintenant
libérés après cette requête ponctuelle. Le chemin, son plan physique, le champ de
visualisation et la configuration du service restent disponibles ; une requête
ultérieure peut reconstruire le solveur. La route de base partagée reste intacte.
Aucun contrat ni réglage public C++/C/Java ne change.

Deux nouveaux replays incrémentaux Volume, aller et retour, échouaient avant sur
la huitième requête, après sept variantes. Après : **8/8 variantes**, **2/2 arrivées**
par cas, 19 340 472 octets retenus sous le même plafond de 128 Mio. Le garde
`formation-routing` les conserve avec dix autres scènes : **76/76 arrivées**, plus
les anciennes suites Studio formations/CBS. Clang-tidy passe sur l'unité modifiée.

Les diagnostics 12/24 préparent désormais **48/96 variantes** sous les mêmes
budgets, mais leur recherche CBS atteint encore 1 000 000 expansions avant la
première admission. Ce second problème n'est pas fermé par le correctif mémoire.
Les recherches inutiles dans la borne de coût constituent la prochaine investigation.

`validation.zip` conserve les contre-tests, replays et journaux ; `manifest.json`
donne leurs empreintes. Rejeu :

```powershell
python tools/test/development.py --scope formation-routing --build build/Windows/native-dev
```

Le contrôle négatif utilise `80a12576` ; le scénario à deux membres permet de
franchir la publication initiale des routes et isole le refus du catalogue.
Les refus 12/24 sont conservés, sans seuil relevé ni réussite déclarée.
