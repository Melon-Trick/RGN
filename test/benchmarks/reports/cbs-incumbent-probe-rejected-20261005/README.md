# CBS : certificat réalisable en ordre de contexte, essai rejeté

PLAN-001 / ARCH-001, rapport du **5 octobre 2026**, mesures du 4 octobre,
référence `6de4268a7ee82c630de5189d2113ffd494e03a84`. Construction payée d’un candidat complet
avec l’oracle physique natif, puis recherche CBS exacte originale. Aucun
prunage, publication du candidat, mode public ou algorithme Java ajouté.
**Rejet au garde de travail** : +104 934/+162 959 contrôles sur 12 ; un seul
certificat sur quatre, les deux 24 restent refusés au million et sans arrivée.
Le code principal et ses binaires restent exacts ; pas de seuil assoupli.

## Cinq catégories et leurs limites

1. **Certificat/mathématiques** : deux substitutions, chacune 2 016 cas et
   16 128 préfixes ; 288 candidats complets par suite. Tailles 1/2/3/8/24/64,
   quatre topologies de conflit, ordre inverse, trois échelles, deux translations
   d’objectif, capacité refusée, absence de départ, faux oracle sans restrictions,
   infinity/NaN/coût négatif. Vérification indépendante de toutes les paires et
   somme canonique ; énumération6^n pour n≤3 confirme qu’un certificat réalisable
   n’est pas inférieur à l’optimum. Cela ne prouve pas que cette construction
   trouve toute solution réalisable, ni que son résultat est optimal.
2. **Refus/ownership** : budgets 0/1/3/7 et annulation, traces et charges exactes
   par substitution, aucun crédit caché.18 plafonds PMR mesurés, refus avant
   capacité/overflow, leases 0. Trois cas supplémentaires couvrent exception
   hôte après contrôle payé, étendue incomplète avant callback et débordement
   de somme de termes finis. Observateur local emprunté noexcept, non copiable,
   enregistre aussi le préfixe d’une exception. Inconnu ne signifie jamais noPath.
3. **Services et anciens consommateurs** : admission des points et somme
   d’objectif partagées,16 cas de capacité et deux accumulations partielles.
   Cinq consommateurs recompilés passent : fixed/catalog/wide optimality,
   catalog-engine et catalog. Les anciennes preuves CBS11/Recast18/coordination35/
   Java/publication restent datées par identité de production, sans nouvelle
   campagne globale. Le refus streaming antérieur demeure échec/inconclusif.
4. **Studio/ressources** : quatre originaux12/24, aller/retour. Deux 12 arrivent
   avec mêmes routes et objectif 57,51666966639459 ; le seul candidat réalisable
   coûte 58,28333637304604 et n’est pas utilisé comme résultat optimal.
   Les deux24 refusent au million, physique `not_simulated`. Scratch non accru,
   mais travail12 accru ; arrêt avant variantes/CPU/broad. Ce résultat diagnostique
   ne qualifie pas une optimisation. La réparation des déclarations de copie
   conserve exactement l’objet natif mesuré, hash/commande retenus.
5. **Architecture/conventions** : contrat du builder séparé, politique dans
   `incumbents/context_order.h`, certification/objectif et capacité communs,
   composition centrale, observation et sortie séparées du calcul. PMR possédée
   localement, snapshots/callbacks empruntés ; contrôles et publication originale
   restent chez le scheduler. Lint strict2 propre après correction des imports
   directs et ownership ; campagne cognitive47→2, génération6/6, préfixes7,
   certificat8, builder5, observateur1, objectif4. Ancien moteur22 inchangé.
   Défauts initiaux et collision de nom d’un helper dans la seule copie candidate
   retenus avec leurs corrections. Gardes Java/RGN/IDE/diff passent ; figures
   inspectées. Aucune source supprimée ou package vidé, pas de conformité globale.

| Original | Certificat / objectif | Travail du certificat | Contrôles avant→essai | États avant→essai | Delta scratch (octets) |
| --- | --- | ---: | ---: | ---: | ---: |
| catalog-12-volume-False | oui, 58.28333637304604 | 111114 | 704224→809158 | 907→907 | 0 |
| catalog-12-volume-True | inconnu | 163772 | 163975→326934 | 53→53 | 0 |
| catalog-24-volume-False | inconnu | 37758 | 1000000→1000000 | 371→346 | -19696 |
| catalog-24-volume-True | inconnu | 38368 | 1000000→1000000 | 198→193 | -5896 |

![Variation des contrôles payés](work.png)

Rouge : hausse refusée ; vert : égalité ou baisse. Axe commun en contrôles.
Le total inclut l’effet sur le cache partagé : ce n’est pas simplement la somme
de l’ancien total et du travail de construction.

![Variation du scratch retenu](resources.png)

Même configuration Linux x86_64 Clang22 Release CPU, scènes et quotas ; axe
commun en octets. Un pic plus bas à quota épuisé ne prouve pas un meilleur solveur.

## Recherche et décision

L’idée de conserver un incumbent avec une borne inférieure apparaît dans
[AOC-CBS](https://arxiv.org/abs/2608.08175). Nous n’implémentons ni sa preuve
ni son portfolio : RGN utilise ses catalogues physiques finis, ticks, holds et
oracles retenus. Un plafond réalisable ne permet que des coupes justifiées par
une borne admissible ; il ne transforme pas un candidat en optimum.

Prochaine action : mesurer sans modifier la recherche les enfants de coût
exactement égal au parent, puis les possibilités de réduction de conflits
sous les domaines existants. Le
[bypass continu](https://arxiv.org/html/2312.16106v1#S4.SS1) remplace un chemin
à coût inchangé et moins conflictuel, puis réinsère le nœud. Sa transposition
à RGN reste à prouver : aucun état/clé admis ne doit muter, aucune contrainte
ou feuille réalisable ne doit être perdue, égalité exacte sans epsilon.
Mesurer d’abord les occasions, puis contrats exhaustifs et gardes courants.
PLAN-001/ARCH-001/REG-002 restent ouverts ; huit 24 refusés en production.

`evidence.zip` : **120 entrées /684860 octets**,
SHA-256 `55a36beffe9d47d0a8cea7126f379cce706990e00feaf06e04c6c544c9354453` ; CRC, hashes et contenu relus.
