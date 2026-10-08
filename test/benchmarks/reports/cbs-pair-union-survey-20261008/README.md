# CBS : unions de paires et supports optimaux

PLAN-001 / ARCH-001 · 8 octobre 2026 · parent `6d108cac`.
Banc privé ; aucun comportement activé dans main.

Le choix du groupe compte :13 des66 unions des douze paires disjointes renforcent
leur somme. Le meilleur groupe ajoute1,416666740551591 s, contre0,5166666936129332 s
pour le classement historique. Cinq unions disjointes donnent une marge exacte
de3,2000001668930054 s :la borne passe de119,00000620633364 à122,20000637322664 s
dans ce modèle relaxé. Aucun témoin de plan complet ou arrivée24 n'en découle.

Le coût des12 paires plus66 solves,4 803 691 contrôles cumulés, exclut un scan
exhaustif gratuit dans une requête native au million. Un autre banc construit
toutes les solutions au coût optimal de chaque paire, puis teste leurs contacts
croisés. Il retrouve exactement les13 unions utiles :53 unions ont un témoin
à la somme des deux minima,13 en sont privées. Le successeur de coût certifie
alors seulement un petit écart strict ;il ne calcule pas la marge complète du
groupe. Les douze supports contiennent respectivement1/2/1/1/1/2/2/1/1/1/2/1 tuples.

## Cinq catégories

1. **Snapshot,objectif et solve commun.** 96 routes/30060 points exacts issus du
   retour24 réel. Les douze coûts de paire reproduisent exactement leurs propres
   certificats de la racine native, convertis depuis le double round-trip sur
   sa grille dyadique. Admission,arrivée canonique,départs,indices,contacts,
   cache relatif,matching,frontière et CBS sont les services natifs ;aucun solveur
   recopié. Hors corpus :tous les départs0–100 sont permis,holding élargi,
   obstacles extérieurs,trous unaires et contraintes DBM supprimés. La relaxation
   fournit une borne, pas une admission dans le monde d'origine.
2. **Portabilité et physique.** Sources finales sur GCC13 Windows,Clang22/GCC13
   Linux et ASan/UBSan,NDEBUG/Werror. Par build,quatre variantes :original,ordre
   des participants,échelle×2/translation et permutation d'axes. Total1248
   optima pair/quartet et1056 relations de supports, identiques en coûts et
   compatibilités. Toutes les solutions retournées repassent les contacts natifs.
   Les phases antérieures sont conservées distinctement et ne sont pas additionnées
   au total final. La référence native livrée n'est pas modifiée.
3. **Indépendance et régressions.** Le domaine ordinaire confirme66 des78 optima
   du domaine relatif. Ses12 autres solves refusent au million, sans publier de
   coût ;ils ne sont pas des optima indépendamment vérifiés. Par build,288 modèles
   de support/successeur contre énumération exhaustive,trois échelles et quatre
   permutations de routes ;65536 matrices de contacts contre oracle indépendant.
   Deux mutants compilés rouges :quatrième participant oublié et successeur non
   strict. Les12 minima physiques font aussi l'objet de la jointure exacte avec
   les certificats payés du lot historique, et les53/13 relations avec les optima.
   Le packing est revérifié par les8192 sous-ensembles des13 arêtes positives,
   contre le programme dynamique, avec sommes dyadiques exactes et acteurs disjoints.
4. **Ressources et architecture.** Quatre refus par build :travail,nœuds,mémoire
   et support interrompu ;aucun résultat partiel publié,PMR entièrement libéré.
   Budget séparé par solve1 000 000 contrôles/4096 nœuds/64MiB. Ports statiques
   explicites d'objectif,contacts,départ,admission et recherche ;ownership non
   copiable,borrows synchrones. Coût successeur,construction du support,compatibilité,
   transformation,mapping et I/O séparés. Strict complet/complexité≤17 sur les trois
   unités finales, sans nouvelle suppression ;refus initiaux18/20/19 et corrections
   conservés. Le graphe de compilation découvre218 inputs natifs, tous égaux à
   HEAD ;gardes complémentaires du précédent lot également inchangées. Pas de
   scan d'architecture global actuel ni modification d'ABI/Java.
5. **Mesures et provenance.** Arrêt d'un suffixe dont le coût est déjà trop élevé :
   support complet330899→181148 contrôles dans le banc original, résultats identiques.
   Les181148 comprennent129792 de copie/index/admission/contrôle d'horloge,
   47235 de construction des supports et4121 de successeurs/relations. Pic PMR
   demandé4543424 octets, hors copies d'entrée/vecteurs de diagnostic et métadonnées
   d'allocateur ;ni RSS ni mémoire totale. Aucun crédit de quota ou gain CPU natif
   revendiqué. Sources,producteurs,commandes,refus,empreintes et CRC conservés ;
   figure du framework de visualisation inspectée.

![Marges et travail des bancs](supports.png)

Bleu :marge d'un quartet ;orange :solves complets ;vert :détection optimisée.
Les numéros désignent les paires suivantes, uniquement comme données du banc :
0=(0,2),1=(1,3),2=(4,5),3=(6,7),4=(8,9),5=(10,11),6=(12,13),
7=(14,15),8=(16,17),9=(18,19),10=(20,22),11=(21,23).
Le packing exact choisit(1,2),(3,4),(6,7),(8,9),(10,11), sans acteur partagé.
Ces identités n'entrent dans aucune décision de production.

## Suite et limites

Construire un port natif privé de supports aux minima des paires déjà certifiées,
avec leurs capacités réelles,leur géométrie empruntée et leur preuve d'objectif
complet. Détecter les supports incompatibles avant de payer un solve conjoint ;
vérifier strictement capacité,provenance,normalisation et exceptions. Le petit
successeur fournit un plancher distinct de l'objectif complet du quartet ;ne pas
les confondre, soustraire un coût global ou additionner des groupes qui se recouvrent.
Qualifier ensuite l'utilité dans la file native et les huit grands cas au quota
original avant toute activation. Les résultats présents ne suffisent pas à cela.

Les travaux [Beyond Pairwise Reasoning](https://jiaoyangli.me/files/ShenICAPS23.pdf)
motivent le contrôle d'alternatives incompatibles et distinguent la réutilisation
sous les mêmes contraintes. Leur modèle de MDD discret n'est pas celui des
trajectoires continues RGN ;aucun code ou théorème de vitesse n'est transféré.

Les anciens Studio/Recast restent datés dans leurs rapports ;aucun nouveau rejeu
global de production n'est revendiqué après ce diagnostic. Huit refus exacts,
onze tickets actifs ;aucun ticket clos,qualification CPU/Java/GUI/GPU ou progrès
universel. `development.py --scope docs` vérifie seulement diff et revision.
