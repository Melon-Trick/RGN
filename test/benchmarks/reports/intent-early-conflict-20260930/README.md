# Conflits de prévision vérifiés progressivement — 30 septembre 2026

Base `198aec6f`, Windows ARM64 Release. Les trajectoires terminées sont désormais
comparées immédiatement, avant de calculer les acteurs suivants. Le certificat
continu, les rayons physiques, les budgets et la publication atomique restent
identiques. Le contrôle des paires a son unité propre ; l'orchestration réutilise
la politique d'interruption existante. Aucun changement d'ABI ou de configuration.

Une position terminale reste occupée. Une dernière portion stationnaire virtuelle
prolonge chaque paire au-delà de ses deux arrêts, sans allouer ni modifier les
trajectoires. Après les deux arrêts, leur position relative est constante : une
extension jusqu'à l'horizon d'un troisième acteur n'ajoute aucun conflit possible.
Les caches acceptés conservent toujours leur horizon global pour l'exécution.

## Validation

- Régression rouge sur l'ancienne version : un conflit des deux premiers acteurs
  était masqué par le budget épuisé du troisième. Verte avec la correction.
- Arrivée tardive contre un acteur arrêté, ordre inversé, horizons distincts,
  budget partagé et priorité de l'annulation vérifiés.
- **30/30** contrats de coordination et suite Java FFM/Spotless/Javadoc passent,
  en **20,90 s**, compilation comprise.
- **6/6** consommateurs Studio passent ; **7/7** contrôles de session/actions,
  dont le corpus Recast de déformation, passent également.
- Trois unités clang-tidy passent avec les avertissements du projet en erreurs.

## Reproduction dense et limite ouverte

Même scène, mêmes plafonds, mêmes 151 pas physiques et mêmes positions :

| Mesure | Avant | Après |
| --- | ---: | ---: |
| Pas de prévision cumulés | 24 576 | 1 219 |
| Pic de mémoire retenue | 1 193 288 octets | 190 792 octets |
| Vérifications de segments entre paires | 0 | 377 |
| Motif de refus de prévision | Budget épuisé | Conflit agents 2/1 |

Le conflit apparaît à 1,7581 s dans la prévision. **Le mouvement dense reste refusé
à 2,5167 s** : la projection réactive ne trouve pas de vitesse certifiée pour
l'agent 16. Ce lot améliore le diagnostic et évite du travail inutile ; il ne
clôt pas la congestion, les destinations occupées ou PLAN-001. Aucun gain de
temps global n'est annoncé.

`validation.zip` conserve la scène, les rapports avant/après, le test rouge,
les validations et les expériences rejetées. Augmenter seulement les plafonds
révèle le même conflit ; réduire naïvement l'horizon d'anticipation fait échouer
la foule plus tôt. Ces essais ne sont pas dans le code livré.

Rejeu : `beyond-the-stars.editor-report.exe ground-admitted.json report.json 240`.
Les prévisions échouées restent des refus explicites, jamais des succès physiques.

## Isolation du refus restant

`diagnostic-variants.zip` conserve trois essais supplémentaires. Désactiver le
flow field reproduit exactement le refus à 151 pas ; choisir ORCA au lieu du
freinage réciproque refuse à sept pas. Une seconde projection avec horizon
conservateur lié à l'accélération observée, dans le même quota total, ne repousse
le refus qu'à 156 pas : son patch est conservé mais **rejeté et retiré**.
Le binaire Studio est reconstruit avec le code validé. Il faut travailler sur
la faisabilité de la continuation collective, pas changer les limites de la
scène pour annoncer un succès.

L'audit de méthodes des trois unités ne relève aucune duplication substantielle
exacte. Une ressemblance normalisée préexistante assemble sept champs dans deux
contrats sans rapport (`MotionControl` et profil d'intention) ; elle ne justifie
pas de fusion. Les limites du parseur restent explicites dans `duplication.json`.
