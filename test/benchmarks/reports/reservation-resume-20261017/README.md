# Reprise des réservations : un refus ne devient plus un arrêt définitif silencieux

Qualification du17octobre2026 — PLAN-001 / ARCH-001. Correction de la transition
Studio, **noyau natif, ABI1.127, défauts et budgets inchangés**. Les deux refus
du placement réactif107/109 restent ouverts ; ce lot ne prétend pas les résoudre.

## 1. Cause commune et correction

Après un horaire `noPath`, la politique configurée peut publier un freinage sûr,
puis demander une reprise quand tous les corps sont au repos. L’ancienne reprise
pouvait republier un autre freinage et compter cette publication comme une reprise
réussie. L’appelant effaçait ensuite sa demande : aucun mouvement ni échec visible,
et aucun nouveau travail utile. Deux corps face à face reproduisent120pas de ce
silence, deux récupérations « réussies », zéro distance et aucune arrivée.

Le contrat privé `ReservationRecoveryRequest` distingue réconciliation, freinage
explicite et reprise. Seule la réconciliation peut utiliser le repli configuré.
Une reprise réemploie les prévisions et la publication natives ; si elle refuse,
Studio conserve l’occupation certifiée précédente et expose
`reservation_recovery_failed`, sans publier de mouvement ni compter un succès.
La demande est consommée avant l’appel, sans effacer une transition ultérieure.
Le freinage volontaire et les reprises réalisables gardent leurs contrats.
Aucune décision ne dépend d’une carte, coordonnée, population ou identité.

Ce refus concerne les routes/horizons admis, **pas une preuve d’impossibilité
physique dans le monde**. Le correctif améliore le diagnostic et la sûreté de la
machine d’état ; il ne crée pas un chemin ni un horaire auparavant indisponible.

## 2. Rouge/vert, domaines et état conservé

Le nouveau CTest échoue sur la référence avant correction. Huit variantes couvrent
Ground/Volume, deux ordres et deux échelles corporelles ; elles passent ensuite
sur Windows et Linux. Chaque cas vérifie : admission du freinage configuré,
refus de la reprise, deux tentatives/un seul succès, verdict arrêté/échoué,
zéro pas et poses/vitesses/accélérations inchangées. Chaque liaison échantillonne
encore son occupation dans la vraie table ; le groupe n’est jamais libéré.

Trois comparaisons CLI utilisent des entrées identiques avant/après : CBS exact
aux quotas fixes, CBS borné au budget temps/mémoire, et priorité. Pour les deux familles CBS, la référence
reste incomplète120pas et le candidat refuse avant le premier mouvement. La
priorité refusait déjà avant le mouvement ; elle reste un contrôle inchangé. L’oracle
indépendant des corps balayés contrôle ces paires et les huit rapports de chaque
plateforme. Les compteurs et premiers échecs proviennent des sorties natives.

![Occupation conservée et reprise refusée](resume.png)

Bleu : trajectoires observées ; sombre : position finale sans échec déclaré ;
rouge : refus déclaré ; pointillés : région demandée. Axes identiques. Les deux
vues restent à zéro arrivée : le progrès est un refus correct, pas un succès
inventé. L’attente120pas de gauche ne constitue pas une durée d’exécution gagnée.

## 3. Anciens consommateurs et ressources

**48/48 CTest Windows**, puis Gradle `check nativeTest`, Javadoc et publication
locale ; **48/48 Linux** depuis le build configuré et une copie de sources
vérifiée. Le scope permanent `reservation-recovery` ajoute réservations ordinaires,
CBS, actions et trafic réservés au scope réactif. Les anciens tests de freinage
volontaire, attente et reprise réalisable passent. Corpus Recast édités aller/retour,
formations, contrôleurs, capsules et consommateurs C/Java restent couverts.
Desktop Windows compilé ; pas de qualification GUI interactive.

L’archive native Linux est bit-identique à celle du commit `2d536585` :
`eba1718badb1d8181dcecae403ad5871b0b8d0f9adab9a07743dd392983803bd`.
Les **21 contrats et21 comparaisons** du [lot précédent](../ground-reactive-arrival-20261016/README.md)
restent des preuves héritées par cette identité, pas une nouvelle campagne.
Aucun gain CPU n’est revendiqué. Les trois profils CPU de ce même lot restent
accessibles ; ce changement de transition n’ajoute aucun algorithme de recherche.
La parité de l’orchestration réactive complète des hôtes C/Java reste ouverte.

## 4. Revue et sanitizers ciblés

Clang22 strict passe sur l’orchestration et la fixture. GCC13 et Clang22 passent
ASan/UBSan sur **une unité de production et la fixture** ; les autres bibliothèques
restent Release. Ce passage partiel ne certifie pas le projet entier.
Un profil supplémentaire499Hz/DWARF64K couvre les huit refus : aucun échantillon
inconnu ni perte, mêmes huit verdicts et traces avec/sans instrumentation.
Période CPU échantillonnée0,551s ; reprise73,09% et maintenance37,45% inclusifs,
non additionnables. Ce profil court caractérise ce workload, sans comparaison de vitesse.

![Profil CPU des huit refus](flamegraph.png)

Largeur : CPU échantillonné ; hauteur : pile ; couleurs sans signification métier.
[Mesures et commande](profiles.json), [SVG](flamegraph.svg).

Les assertions vérifient la vraie publication/rétention et le premier refus,
sans répliquer un prédicat de branche de production. La configuration utilisateur
reste l’unique source des plafonds et paramètres ; baseline164 inchangé.

## 5. Pistes testées et écartées, suite

La marge dérivée des corps qui passait6/6 ne résiste pas à la campagne complète :
**107/109→106/109**, deux gains mais trois anciennes réussites perdues, audits109/109.
Les109entrées diffèrent uniquement par `arrival_placement.margin`. Les trois pertes
concernent les flux rapides à huit tournés, sous les trois ordres. **Cette recette
n’est pas intégrée**, aucune valeur par défaut n’est relevée pour la masquer.
[Comparaison](margin-comparison.json), entrées/traces conservées dans l’archive.

Une comparaison de coordination explicite réemploie aussi les services existants :
le catalogue multi-routes passe les trois cas rapides à huit mais refuse les trois
cas à seize examinés (deux échéances1s, un refus de prévision avec65536points autorisés).
L’essai privé placement puis réservations à routes fixes arrive dans quatre cas
sur six, et révèle le défaut de reprise dans les deux autres. **Cette composition
reste refusée dans le produit** ; son patch expérimental est conservé seulement
comme preuve, sans nouvelle source ou mode mort dans la production.

L’action suivante doit produire des destinations/routes dont les accès restent
utilisables en présence des occupations persistantes, puis qualifier leur
coordination temporelle. Une séparation finale seule ne garantit ni accès aux
places ni progression face à face. Conserver les contre-exemples, configurations,
anciens succès et refus ; ne pas changer les règles par scène ou gonfler les quotas.
Les travaux [ORCA](https://gamma-web.iacs.umd.edu/ORCA/) et l’
[extension de Dergachev et Yakovlev avec MAPF locale](https://github.com/PathPlanning/ORCA-algorithm)
distinguent aussi évitement local et coordination ; cette observation oriente
l’enquête, sans constituer une preuve pour notre implémentation.

[Validation](validation.json) · [Identités](source-identity.json) ·
[Archive](evidence.zip) · [Manifeste](archive-manifest.json).
