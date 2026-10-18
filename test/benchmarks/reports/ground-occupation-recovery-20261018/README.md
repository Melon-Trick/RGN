# Freinage certifié sans cible visible — 18 octobre 2026

KIN-001 / PLAN-001, sous le mandat ARCH-001. Référence : `f634268e`.
Le contrôleur peut maintenant freiner puis tenir son repos dans le support retenu
lorsqu’un déplacement d’avoidance masque toutes ses cibles de suivi. Il utilise
le même noyau physique, conserve les curseurs et le mode de freinage du demandeur,
ne déclare aucune arrivée et continue de diagnostiquer la stagnation. Un arrêt
physiquement impossible ou un support refusé reste un refus.

## Cause et périmètre livré

Le freinage terminal existant redemandait une intention géométrique : si celle-ci
était indisponible, il refusait avant de pouvoir calculer un freinage pourtant sûr.
La sonde privée a capturé ce défaut sur un acteur de la rotation mode9 : ancre libre,
commande ordinaire invalide, freinage explicite valide. Le nouvel état d’intention
indépendant retire cette dépendance, sans activer un mode persistant ni recopier
la dynamique. Il couvre aussi vitesse nulle et accélération observée non nulle.
Les deux régressions rouges sont conservées ; les archives natives de référence
correspondent au SHA de la qualification f634 déjà versionnée.

L’intention est une transition interne, pas une nouvelle famille d’algorithmes.
Le contrat privé reste dans le contrôleur ; le calcul de métadonnées est un helper
pur, la sélection reste séparée et toute certification passe par le noyau commun.
Avec P points et S échantillons d’arc : suffixe discret O(1), extrémité courbe
O(log S), mémoire auxiliaire/retenue O(1), sans copie du chemin ni allocation.
Callbacks, certification et destruction ont leurs coûts séparés. Complexité
cognitive : première version de l’intention 43 → 33 après extraction ; helper 4.
L’ancienne intention était à 32 ; noyau physique 21 → 25 avec le suivi du nouvel
état. Les wrappers ne sont pas présentés comme une réduction du moteur.

C et Java restent consommateurs du contrôleur natif : revue du transport de la
commande, du diagnostic et du consommateur Studio ; aucun algorithme Java ajouté.
Javadoc mise à jour. Aucun membre de données, identité de mode, champ ABI,
réglage ou défaut ajouté : ABI 1.131 / 561 exports conservés. Les audits globaux
ARCH-001 et les autres obligations KIN-001 restent ouverts.

## Cinq catégories de validation

1. **Régression et variantes.** L’oracle de prisme indépendant reproduit le refus
   avant correction. 72 variantes passent : trois axes, deux signes, trois
   échelles, deux observations dynamiques et deux représentations de route.
   Les routes ont un préfixe déjà consommé. Hermite utilise un look-ahead positif ;
   le discret utilise les réglages publics couplés look-ahead/tolérance de waypoint
   nuls pour exposer le waypoint masqué. Les 18 anciennes récupérations de bordure
   restent passantes. Les littéraux appartiennent aux fixtures.
2. **Sûreté et cycle de vie.** Chaque commande des 180 pas respecte support,
   vitesse, accélération, décélération et jerk originaux ; repos exactement nul,
   aucune arrivée, diagnostic stalled conservé. Refus d’un maintien interdit et
   d’une collision inévitable, rollback sur exception hôte, maintien du mode
   explicite et reprise du suivi après correction de l’observation passent.
3. **SDK et consommateurs.** 61 contrats finaux Windows et 61 Linux passent,
   avec corpus Recast, directions/éditions, prédiction, incrémental, formations,
   intents, frontières C/Java, FFM et publication Maven locale. Deux passages
   préliminaires de 12 contrats sont conservés séparément. Le desktop Windows
   est compilé ; aucune session GUI interactive n’est qualifiée. Le build Linux
   headless ne possède pas `rgn.editor` : son premier refus est conservé ; seul
   ce target de compilation est retiré, les 61 tests restent identiques.
4. **Compilateurs et revue.** GCC dans les deux builds configurés ; complément
   Clang 22 et ASan/UBSan sur les deux unités natives modifiées et la fixture,
   six étapes réussies chacun, autres objets non instrumentés. Revue stricte
   des deux unités propre après ajout de l’import direct cstddef. L’objet Windows
   est byte-identique avant/après cet import : les 61 contrats ne sont pas
   réannoncés comme une seconde campagne. Conversions implicites de l’oracle et
   erreurs de recettes corrigées ; reçus initiaux conservés.
5. **Historique et ressources.** Les six grands cas par plateforme conservent
   tous leurs faits natifs hors les six champs CPU déjà exclus par le comparateur,
   les réussites individuelles et leurs audits balayés. Les scènes sont identiques
   aux références ; les audits sont réutilisés seulement après égalité complète.
   Les 19 exécutables de benchmarks identiques conservent leurs preuves datées.
   Les deux modifiés passent leurs contrats absolus, métriques et comparaisons
   temporelles avec contrôles : Engine 47,19 → 47,43 ms ; avoidance 81,24 → 80,61 ms,
   huit échantillons par rôle, règles originales. Aucun gain CPU ou plafond RSS
   n’est revendiqué ; les refus historiques restent dans leurs rapports.

![Commandes natives et maintien au repos](brake-trace.png)

Vert : positions intégrées et normes 3D des commandes natives ; 180 pas de
0,01666666753590107 s, dernier état v=0 et a=0, aucune arrivée déclarée.
La figure a été inspectée. Elle illustre une variante, pas toute la campagne.

## Essai de relance exclu et suite

Trois sondes après enregistrement du rapport conservent les faits simulés et ne
publient aucun plan. Des routes géométriques existent encore pour beaucoup de
membres immobiles ; cela ne prouve pas leur exécution collective.
L’essai privé réarme seulement après augmentation stricte des occupations finales,
avec crédits cumulés par acteur, plafonds et scènes inchangés. Sa table de crédits
est diagnostique, non admise au ledger ; mémoire, architecture et ports C/Java de
cette politique ne sont pas qualifiés. Il reste exclu :
mode1 inversé 44 → 40 fins observées et rotation mode1 44 → 42, malgré la sûreté.
Ses trois contrôles à 64 restent identiques. Mode9 tourné passe initialement de
40 à 52, puis s’arrête sur la commande invalide capturée.

Avec le noyau corrigé, le même essai privé mode9 atteint 64 fins observées en
3 189 pas (16 événements d’arrivée ; verdict natif failed conservé). Le mode1
inversé reste à 40/64 au plafond de 3 600 pas. Ce résultat diagnostique **ne livre
pas cette politique**. Dans la politique actuelle, les six configurations restent
à 64/44/44 pour mode1 et 64/40/64 pour mode9, sans modification de leurs faits.
Les six configurations (originale, rotation et inversion des deux modes) utilisent 64 acteurs et
3 Mio explicites ; les plafonds d’expansions/paires ne sont pas relevés.

Prochaine action : réduire et corriger les deux régressions de relance, avec
contrat de contrôle et crédits cumulatifs ; ne pas intégrer le simple réarmement.
Capsules lentes, réservations, topologies/ports, physique hôte et autres chantiers
PLAN-001 restent ouverts. Les huit grands optimums CBS exacts restent hors du
[périmètre de clôture accepté](../../../../docs/cbs_delivery_scope.md).
Aucune case de remaining ni aucun ticket n’est clos : 108 cochées, 104 ouvertes.

## Reçus et reproduction

[Qualification](qualification.json) · [Archive](validation.tar.xz) ·
[SHA-256](validation.sha256). L’archive contient les recettes/rapports sous
`ground-occupation-recovery-20261018/` et les sources qualifiées sous `source/` ;
chaque entrée est relue et vérifiée contre le manifeste. Les références natives
et exécutables gelés restent des entrées de validation, sans nouvelle racine VCS.

Les recettes composent les scopes documentés motion-tracking, support-consumers
et studio-stationary-guidance dans development.py : 61 tests, sans désactivation
ni timeout relevé. Sous Windows, policy `final-development-policy.json` ; sous
Linux headless, `linux-final-development-policy.json`. Le wrapper Git local aux
recettes Linux utilise Git Windows pour son checkout, sans modifier la configuration
commune ; les rapports WSL sont écrits sous /tmp puis copiés après achèvement.
La trace se rejoue avec la recette archivée `trace_brake.py`, puis :

```sh
python3 tools/visualization/render_braking_recovery.py build/ground-occupation-recovery-20261018/brake-trace.csv build/ground-occupation-recovery-20261018/brake-trace-final.png --time-step 0.01666666753590107
```
Les scripts privés de relance sont des entrées de diagnostic, absentes du produit.
