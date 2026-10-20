# Certification géométrique après conservation des courbes admises

20 octobre 2026 — PLAN-001 / KIN-001 / ARCH-001. Base `89a02951` ; SDK de
référence natif `a81c6aae`, dont les sources natives n'ont pas changé entre ces
deux commits. **Lot qualifié dans les cinq catégories ci-dessous.** Aucune
case de `remaining` close et aucune réparation collective annoncée.

## 1. Cause commune et contrat

Le rejet d'une capsule majorant une courbe ne démontre pas la collision de cette
courbe. Le premier [essai adaptatif](../curve-adaptive-certificate-20261020/README.md)
certifiait plus tôt des courbes différentes, mais perdait une fin observée dans
les deux grands rejeux avant. Cette variante conserve donc chaque courbe déjà
certifiée et la sélection historique entre candidat optimisé et baseline arrondie.

Si tous les essais de réparation configurés échouent, sans baseline certifiée,
un dernier passage peut certifier plus finement la **proposition initiale déjà
stockée**, après lissage et insertion des spans de bordure. Il ne rappelle pas
le lissage hôte, ne génère aucune nouvelle réparation de nœud/tangente, ne
rembourse aucun crédit et ne change aucun réglage ou défaut. Les compteurs
géométriques et le ledger restent les mêmes. L'identité du support est vérifiée
avant ce passage et à la publication.

Le noyau commun `CurveIntervalCertificate` conserve le balayage complet au
rayon du corps plus la majoration locale, arrondie vers l'extérieur. Seul un
refus géométrique typé autorise une subdivision supplémentaire. Un midpoint
libre n'est jamais un certificat d'intervalle. Refus inconnu, d'exécution ou de
ressource, ainsi qu'une borne numérique non finie, interdisent cette étape.
Une majoration déjà plate impossible à subdiviser reste non certifiée ; un vrai
épuisement de samples ou de résolution requise reste `sampleBudgetExceeded`.

Pour N nœuds, capacité de samples S et profondeur paramétrique P : O(S+P)
visites par span ; O(N(S+P)) au pire pour le passage final, O(S+NP) sur réussite
sous l'admission globale. Pile O(P), nœuds/samples retenus O(N+S). Les coûts des
oracles, allocations et destructions sont séparés. Ce n'est pas un gain
asymptotique. Le noyau est séparé de la sélection/publication, derrière les
contrats existants de trajectoire et d'oracle ; aucun mode public n'est ajouté.

## 2. Deux contrôles rouges et contrats géométriques

La même fixture valide est reliée à deux SDK immuables : le SDK original refuse
les nouvelles courbes ; le SDK adaptatif rejeté remplace des courbes déjà
certifiées et dépense des requêtes supplémentaires. Les deux sorties `1` sont
des contrôles rouges attendus, conservés, pas des passages fonctionnels.

Le candidat passe **72 variantes de certification nouvelle et 72 de conservation
d'une courbe existante** : axes, signes, échelles, translations et sens. Sur
chaque courbe existante, sample count, positions, tangentes, courbures, distances
et nombre de requêtes sont identiques au même oracle booléen historique. Le
callback hôte est appelé une seule fois pour la proposition sauvée. Les 3 120
propriétés de sampling linéaire et les anciens contrats Ground sont conservés.

Collision intérieure réelle, quota de trois samples, six refus non géométriques,
oracle historique et exception conservent leurs contrôles. Les vrais ports
Volume exécutent **12 configurations C et 12 Java par OS**, avec leurs limites
publiques et apex source conservé. Aucun algorithme n'est recopié dans les bindings.

## 3. Consommateurs historiques, plateformes et mémoire

Les mêmes **76 contrats sélectionnés Windows et Linux** passent, avec la suite
Java FFM et publication locale sur chaque plateforme. Les listes de sélection,
JUnit et logs sont conservés. Les contrats providers sur Dungeon/Undulating
parcourent les mondes externes édités dans les deux sens ; les corpus de suivi
Ground et de replanification Studio restent sélectionnés. Ce passage ne remplace ni toute la suite Studio
ni une session GUI interactive. Windows compile desktop et rapporteur ; Linux
compile le rapporteur headless. L'interface publique, les fonctions inline et les
membres de données du header de trajectoire restent identiques après retrait
exact de la seule déclaration de helper **privé statique** ajoutée. ABI C,
identités publiques, schéma et défauts ne changent pas.

Clang 22 compile strictement le propriétaire et les deux fixtures. ASan/UBSan
instrumentent le propriétaire modifié et la fixture, reliés au reste du SDK de
référence non instrumenté : portée partielle. Memcheck : **9 542 allocations et
libérations, zéro erreur/fuite**, 14 146 845 octets alloués cumulés ; pas un pic RSS.
Le premier probe C refusait le lien faute de wrappers C dans le SDK C++ seul ;
la fixture de conservation a aussi conservé son refus initial pour nom de
variable erroné. Les vrais passages C sont ceux des arbres CMake finaux.

La première campagne Linux a été interrompue après sa reconfiguration et des
compilations, sans reçu final exploitable : aucun passage ne lui est attribué.
La reprise réutilise l'arbre configuré et copie les reçus sauvés pendant le
processus, puis tous les artefacts finaux avant fermeture WSL. Un prélèvement
CMake de cinq échantillons est insuffisant pour attribuer son coût ; aucun gain
d'outillage n'est revendiqué.

## 4. Grands rejeux Studio et limites de livraison

Les douze rejeux du SDK complet passent leurs gardes de conservation individuelle
et audits physiques, scènes, plafond de 3 600 pas et timeouts inchangés. L'arrêt
anticipé après toutes les observations terminales conserve le même nombre de pas
que sa référence. Les références Windows et
Linux ont leurs configurations historiques propres ; elles ne constituent pas
une comparaison inter-OS à configuration identique. Les cas avant
conservent 61 fins observées et 26 événements d'arrivée, avec audit physique
passant. Chaque réussite de chaque participant est conservée ; aucune nouvelle
première défaillance. Les verdicts natifs `failed` restent présents : ces passages
sont des non-régressions, pas douze navigations collectives réussies.

Les deux figures emploient les positions exportées par `sampleSpan` natif,
sans construction de courbe en Python : courbe déjà certifiée identique, et
certification de la proposition initiale. Pour cette dernière, la référence
utilise explicitement une corde maximale plus fine, 0,25 m contre 4 m ; ce n'est
ni une comparaison CPU ni une preuve de progression collective.

Les neuf grands refus Ground restent ouverts. Les prévisions sérielles privées
et leurs [refus d'ordre](../ground-serial-feasibility-20261020/README.md) ne sont
pas une publication/exécution collective. Le témoin sériel est aussi rejoué avec
le SDK corrigé, le noyau de recherche partagé et l'adaptateur implicite privé :
un membre termine, puis le second épuise les **8 192 pas physiques cumulatifs** ;
deux membres restent. La réussite du producteur vérifie l'exécution du diagnostic,
pas `conditional_complete`, qui reste faux. Cette preuve empêche d'attribuer au
SDK livré les trois fins de l'ancienne variante expérimentale. Aucune admission
mémoire globale ni sélection d'ordre générique n'est qualifiée. Un tri de trajets indépendants peut
produire un cycle de dépendances ; les alternatives spatiales et le contrat
commun de continuation/publication restent à traiter. Aucune marge réduite,
relance implicite ou mutation d'un agent garé n'est introduite ici. PLAN-001 et
ARCH-001 restent partiels ; le périmètre CBS borné accepté ne change pas.

## 5. Non-régression de performance et profil

Les **21 contrats absolus** de benchmark passent ; 17 exécutables sont identiques,
quatre comparatifs emploient huit tours avec contrôles de référence conformes,
sous les seuils originaux. Les seuls champs différents des sorties mesurées
sont temporels. Médianes référence → candidat, en ms :

| Entrée | Référence | Candidat |
| --- | ---: | ---: |
| Engine | 34,314 | 34,622 |
| Avoidance | 66,263 | 66,729 |
| Trajectoire | 81,972 | 86,617 |
| Retarget | 37,638 | 40,759 |

**Aucun gain CPU revendiqué** : trajectoire coûte environ 5,7 % de plus et
retarget 8,3 % de plus dans cette campagne, sous les limites existantes. Les
contrôles passants ne sont pas une qualification universelle des latences.
Le profil périodique du SDK final contient **3 592 échantillons**, zéro événement
perdu et zéro pile inconnue ; ses faits natifs sont identiques au rejeu non profilé
hors temps muraux. Il inclut installation et JSON. Parts inclusives observées :
`MovementController::makeIntent` 29,87 %, `PositionSampling::sample` 16,59 %,
requêtes typées de trajectoire 1,95 %. Ces parts se recouvrent et ne s'additionnent
pas. La première feuille est le contrôle de segment du support stationnaire
(13,53 %). Aucun nombre d'appels n'est déduit d'un pourcentage d'échantillons ;
ce profil n'établit pas une régression causale ni une accélération du correctif.

![Courbe certifiée conservée](export-incumbent.png)

Les courbes orange (référence) et bleue (candidat) se superposent. La ligne grise
est la limite du centre, après retrait du rayon du corps. La figure de la
proposition initiale et le flamegraph inspectés sont dans l'archive de preuves.

`python test/benchmarks/reports/curve-incumbent-certificate-20261020/verify.py`
vérifie les empreintes, contrats, contrôles rouges, refus, issues individuelles
et reçus retenus. `evidence.zip` contient sources gelées, producteurs, logs,
JUnit, CSV et images. Deux rapports avant Linux restent complets ; les autres
gardent leurs faits hors traces/routes, position finale, cardinalités et hash
du JSON brut conservé localement. L'audit physique complet a été exécuté sur les
traces brutes avant projection. Le vérificateur ne simule pas ces traces absentes.
Le `perf.data` brut reste dans le cache Linux indiqué par son hash ; aucun
exécutable ou SDK n'est embarqué. Revue d'architecture ciblée : certificat de
calcul emprunté, orchestration/publication distinctes, noyau unique, réglages
publics conservés. L'audit transversal ARCH-001 reste ouvert.
