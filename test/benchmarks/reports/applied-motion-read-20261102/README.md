# Lecture physique séparée de la clôture Service

Extraction sous ARCH-001/KIN-001 depuis la référence
`067fa6e1bdc67787c3f94bc85a5d468d15bf291f` : la conversion d’une application
physique réelle en observation de mouvement appartient maintenant à l’adaptateur
privé Lab `physics/applied_motion_observation.h`, indépendant de Service et de
ses reçus. `ground_service_completion.h` compose cette lecture puis l’acquittement
natif existant ; son ancien corps de lecture/conversion est retiré.

Le pipeline conserve les propriétaires actuels :

```text
PhysicsWorldAttempt.observeAcknowledged (source réelle, un crédit)
  → observeAppliedMotion (provenance + valeurs possédées)
  → ServiceUpdate.acknowledge (admission/clôture logique existantes)
```

Le contrat emprunte l’attempt/World uniquement pendant l’appel synchrone ;
l’intervalle appliqué, l’ancre et le contrôle originaux restent fournis par
l’hôte. Refus typés, dans l’ordre existant : source chargée, intervalle, ancre,
capacité linéaire. Le résultat possède identité/version et observation, sans
pin de backend, commande ou autorisation future. L’hôte sérialise les mutations
jusqu’à la consommation. Aucune nouvelle validité différée ou transaction de
physique externe n’est déduite de ces valeurs historiques.

## Validation ciblée

Un seul CTest `rgn.lab-physics-branch` par phase/OS, scope `lab-physics-branch`.
Référence, candidat puis sources finales passent sous Windows et Linux.
L’extraction ne corrige pas un ancien comportement : aucun faux rouge déclaré.
Les nouvelles variations exercent directement deux vrais Worlds ayant les mêmes
valeurs numériques, chacun appliqué une fois par paire avant les lectures.

| Catégorie | Paires/OS | Observations / refus |
| --- | ---: | ---: |
| Deux sources courantes | 6 | 12 / 0 |
| Deux sources croisées, mêmes poses | 6 | 0 / 12 `staleSource` |
| Génération du seul autre World changée | 6 | 6 / 6 `staleSource` |
| Intervalle nul/NaN et ancre infinie | 6 | 0 / 12 `invalidClock` / `invalidSource` |
| Crédit de lecture non accordé | 6 | 0 / 12 `workLimit` |

**30 paires, cinq catégories,60 vrais pas Jolt,18 observations et42 refus par OS.**
Trois échelles et deux axes ; valeurs comparées aux observations post-application
réelles. Aucun mouvement ni modification du World pendant la lecture ; deux
crédits de lecture par paire, zéro lorsque le plafond courant les refuse.
Ledger partagé entre les cinq catégories de chaque fixture ; les deux workers
et leurs leases sont libérés entre paires, sans remboursement de travail.
Les réglages sont ceux explicitement choisis par la fixture, gravité nulle ;
aucun défaut, plafond ou mode de production changé.

Les12 326 anciennes lignes natives restent exactes référence/final par OS,
y compris les60 trajets World/Service et36 clôtures du lot précédent. Candidat
et final sont également identiques, après déplacement de l’adaptateur et retrait
d’un include inutilisé. Le nombre exact et les empreintes sont dans
`qualification.json` archivé. Les recompilations finales du consommateur sont
retenues ; huit décisions Clang22 strictes/cognitives sur quatre en-têtes
correspondent aux mêmes empreintes LF que les deux exécutions finales.
La première revue refuse seulement l’include inutilisé `cstddef` du nouveau test.

## Revue de composition et limites

SRP : lecture physique/adaptation de valeurs et admission Service sont séparées.
OCP/DIP : le composite hôte qui appelle Service consomme le résultat physique
typé et sélectionne cet adaptateur Jolt, sans algorithme copié dans Service.
LSP : mêmes valeurs, ordre des refus, débit, durée de vie et absence d’effets ;
la capacité de translation reste explicitement requise. ISP : l’entrée de
lecture ne contient ni Service ni reçu natif. Les valeurs/helpers ne réclament
ni hiérarchie virtuelle ni événement par appel ; les faits de cycle de vie
restent ceux des propriétaires d’application/acquittement existants.

Une revue intermédiaire avait placé la lecture dans `motion_driver_rollout.h`.
Ce noyau de rollout fermé est restauré exactement à la référence ; l’adaptateur
source a son propriétaire physique distinct. Aucun chemin dupliqué conservé.
O(1) calcul/stockage auxiliaire, une lecture déjà chargée, aucune allocation
propre ou champ retenu ajouté. Refcount/destruction du token et coûts backend,
queries/diagnostics restent séparés ; aucune optimisation CPU/RSS revendiquée.

Ces paires sont **deux Worlds indépendants**, pas deux corps interagissant dans
un World commun. Elles qualifient la provenance croisée ; aucune séparation
continue ou collision dense nouvelle n’est démontrée. World Lab conserve son
seul corps piloté. L’acquittement natif reste individuel : il termine le
contrôleur et produit des diagnostics, donc une simple boucle d’acquittements
ne constituerait pas une admission collective atomique. La prochaine action
est d’isoler sa publication terminale et sa rétention, puis de préparer toutes
les admissions avant leur publication collective dans l’autorité existante.
Les lectures préparées seules ne suffisent pas à fermer cette obligation.

Pas d’API/ABI publique, de nouvelle famille, grant, renouvellement, fallback ou
nouveau backend. Contacts denses, autres perturbations/actions et parités
publiques restent ouverts ; **128/222,94 cases ouvertes,11 tickets** inchangés.

## Preuves et rejeu

![Lectures réellement mesurées](observations.png)

Le renderer existant `tools/visualization/render_metric_table.py` affiche les
comptes natifs par catégorie/OS, sans inférence de trajectoire. La table est
inspectée. Sources exécutées, commandes, journaux complets compressés, revues
(dont le refus initial), qualification et rendu sont dans `evidence.tar.xz` ;
`archive.json` vérifie chaque fichier et déduplique les copies identiques.

```text
python -B test/benchmarks/reports/applied-motion-read-20261102/verify.py
python -B tools/test/development.py --scope lab-physics-branch --build build/Windows/editor --jobs 4 --output build/applied-motion-replay --path test/lab/src/physics/applied_motion_observation.h --path test/lab/tests/support/ground_service_completion.h
```

Linux : arbre existant `build/Linux/editor-headless`, sortie explicite sous
`/tmp` puis copie terminée. Aucune campagne Native/Java/Studio/benchmark ajoutée.
Le SDK/runtime n’écrit aucun rapport nouveau ; seuls les outils explicitement
invoqués retiennent cette preuve. Scratch prévu16Mio, taille fermée/retrait
vérifié dans `storage.json`, sans nouvelle copie du SDK ou du build.
