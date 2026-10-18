# Propositions de fin de cohorte au repos — 18 octobre 2026

Base : `825a5f116347820b5a72ebd808492dc2598376ab`, `main`. Nouveau contrat
géométrique C++/C/Java, ABI **1.129**. Aucun réglage par défaut, quota, précision,
contrôle de collision ni sémantique des routes ordinaires n'est modifié.
Le raccordement transactionnel des contrôleurs de production reste ouvert.

## Comportement et architecture

`proposeNavigationRestedArrivals` capture une cohorte complète, y compris ses
membres terminés. Tous doivent être au repos exact dans leurs régions originales.
Chaque membre en attente doit autoriser explicitement le remplacement de son
endpoint généré, et sa nouvelle sous-région entière doit tenir dans sa région
originale avec la précision inchangée. Le résultat est une proposition, pas une
arrivée physique. Les routes/actions obligatoires restent sous autorité de leur
propriétaire ; aucun autre agent n'est déplacé.

Capture, qualification et écriture sont séparées. Le buffer PMR est admis aux
ledgers local et partagé ; refus, annulation et échéance ne publient aucun préfixe.
Le port de sortie et le writer C sont réutilisés. Le confinement point/boule partage
la même règle tridimensionnelle ; le contrat antérieur des sous-régions positives
est conservé. Aucun nouveau framework ni algorithme de barrières n'est intégré. Sur les appels
qui proposent effectivement des sous-régions à 64 membres, le buffer pèse 3 840
octets ; pics de ledger observés 3 840 ou 70 836 octets, charges préexistantes
incluses. Les trois ledgers reviennent à zéro en fin de continuation.
Java transporte les données ; le calcul reste natif.

Le commentaire local détaille les passes O(n), le scratch O(n), la réservation
unique, les invariants et les coûts exclus des callbacks/allocateurs/destructeurs.
Complexité cognitive maximale du nouveau code de production : **9** ; préparation
17→6 après séparation, fixture des variantes 44→10. Aucune conformité globale
ARCH-001 ni amélioration CPU universelle n'est déduite de ces mesures.

## Cinq catégories de validation

1. **Contrat géométrique/autorité** : 36 variantes de taille, translation, axes et
   ordre ; oracle de confinement indépendant, précision exacte, membre terminé
   au bord, refus de cohorte partielle et de grant, entrée invalide tardive.
2. **Admission/exécution/publication** : quotas, pression préexistante, deux ledgers
   distincts ou identiques, libération du scratch, annulation/échéance, lecture
   unique avant écriture et annulation au dernier callback ; sorties intactes.
3. **Compilateurs/frontières** : GCC/Clang et ASan/UBSan ciblés passent ; bibliothèque
   de référence liée non instrumentée. Quatre unités strictes passent. C11 : onze
   cas via dispatch Windows, mêmes onze cas d'entrée directe GCC/Clang Linux.
   Windows : **27/27 CTest**, anciens placements, plans, actions, contrôleurs,
   corpus Ground édités aller/retour et consommateurs de rapports conservés.
   Gradle `check nativeTest` et publication locale passent ; six variantes Java
   plus refus, annulation et ledger partagé. Layouts C/Java contrôlés, anciens
   offsets inchangés. Baseline numérique **164**, imports et six gardes du sélecteur
   de développement passent.
4. **Composition physique privée** : trois captures sphériques sur Ground plat,
   régions originales et précision conservées, construction partagée **3 Mio**,
   plafond supplémentaire explicite **3 600 pas**. Le noyau public remplace le
   helper privé ; aucun fichier de barrières ni réactivation de voisin garé.
   Les trois audits indépendants passent : intégration binaire32, vitesse,
   accélération, jerk, corps balayés, deux réserves numériques natives, régions
   originales et repos exact. Les verdicts initiaux `failed` sont conservés.
5. **Attribution/visuel** : capture finale `perf` à 499 Hz, tampon 512 pages,
   aucun bloc perdu ni symbole inconnu signalé ; tous les faits du rapport sont
   identiques au rejeu non profilé. Poids CPU inclusifs échantillonnés : `improveStops`
   34,71 %, prévisions 26,83 %, certifications de paires 2,29 % ; ces inclusifs
   se recouvrent, et un symbole absent peut être inliné. La proposition native
   n'est pas isolée par cet échantillonnage, ce qui ne démontre pas un coût nul.
   [Flamegraph](flamegraph.svg), [continuations inspectées](continuations.png). Aucun gain CPU n'est revendiqué ; le nouveau
   contrat change explicitement les endpoints générés autorisés, ce qui distingue
   ces observations d'un comparatif à tâche identique.

| Capture | Arrivées privées | Pas supplémentaires | Réaffectations propres | Voisin garé déplacé |
| --- | ---: | ---: | ---: | --- |
| Originale | 64/64 | 4 | 6 | Non |
| Inversée | 64/64 | 2 | 4 | Non |
| Quart de tour | 64/64 | 2 489 | 3 | Non |

La politique privée précédente finalisant les membres individuellement atteint
3 327 pas sur le quart de tour ; elle est écartée. La qualification de cohorte
complète évite de figer précocement un membre susceptible de gêner ses pairs.
Ce constat fini n'est pas une preuve de progrès sur toute géométrie.

## Limites et prochaine action

Les APIs livrent uniquement des propositions géométriques. Le propriétaire doit
encore vérifier les révisions, préparer les plans sous budget, certifier le support
et la dynamique, installer atomiquement le groupe puis exécuter un vrai pas du
contrôleur. Studio n'est pas raccordé à cette nouvelle opération. Les trois
continuations privées ne qualifient ni toutes les scènes Studio, ni les corps
mixtes/inclinés, ni Jolt/une physique hôte arbitraire, ni le RSS du processus.
Les transports Java/C et leurs buffers d'entrée ne font pas partie du scratch
natif borné. PLAN-001/ARCH-001 et les autres obligations de `remaining` restent ouverts.

Échecs d'outillage retenus : nom de vecteur C corrigé au premier build, formatage
Java corrigé, includes directs réparés en revue stricte ; premier lien Linux
réclamant le dispatch complet d'un SDK gelé sans transport C, puis qualification
de l'entrée directe avec ses vrais adaptateurs. La composition privée intermédiaire
gardait un accès JSON au détecteur supprimé ; corrigé dans le générateur d'essai.
Capture perf initiale refusée au quota de pages verrouillées ; essai à petit tampon
avec un bloc perdu conservé comme invalide. La capture finale à 512 pages passe ; les deux précédentes restent invalides.
Ces échecs ne sont pas des passages.

Rejeu public : `python tools/test/development.py --scope rested-arrivals --build
build/Windows/editor --configuration Release --publication`. Les commandes exactes,
identités et résultats diagnostiques sont dans l'archive. Les scripts WSL reprennent
les commandes du build configuré et le SDK de référence gelé ; ils ne reconstruisent
pas l'ancien snapshot de sources.

Preuves : [archive](validation.zip), [identité](validation.json). 297 membres, 11953689 octets ; SHA-256 `13e091904134acbdf55b3f68a8aae40b72e9e92b78f255f7d071feac79f88f57`.
