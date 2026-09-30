# Conflits de prÃ©vision vÃ©rifiÃ©s progressivement â€” 30 septembre 2026

Base `198aec6f`, Windows ARM64 Release. Les trajectoires terminÃ©es sont dÃ©sormais
comparÃ©es immÃ©diatement, avant de calculer les acteurs suivants. Le certificat
continu, les rayons physiques, les budgets et la publication atomique restent
identiques. Le contrÃ´le des paires a son unitÃ© propre ; l'orchestration rÃ©utilise
la politique d'interruption existante. Aucun changement d'ABI ou de configuration.

Une position terminale reste occupÃ©e. Une derniÃ¨re portion stationnaire virtuelle
prolonge chaque paire au-delÃ  de ses deux arrÃªts, sans allouer ni modifier les
trajectoires. AprÃ¨s les deux arrÃªts, leur position relative est constante : une
extension jusqu'Ã  l'horizon d'un troisiÃ¨me acteur n'ajoute aucun conflit possible.
Les caches acceptÃ©s conservent toujours leur horizon global pour l'exÃ©cution.

## Validation

- RÃ©gression rouge sur l'ancienne version : un conflit des deux premiers acteurs
  Ã©tait masquÃ© par le budget Ã©puisÃ© du troisiÃ¨me. Verte avec la correction.
- ArrivÃ©e tardive contre un acteur arrÃªtÃ©, ordre inversÃ©, horizons distincts,
  budget partagÃ© et prioritÃ© de l'annulation vÃ©rifiÃ©s.
- **30/30** contrats de coordination et suite Java FFM/Spotless/Javadoc passent,
  en **20,90 s**, compilation comprise.
- **6/6** consommateurs Studio passent ; **7/7** contrÃ´les de session/actions,
  dont le corpus Recast de dÃ©formation, passent Ã©galement.
- Trois unitÃ©s clang-tidy passent avec les avertissements du projet en erreurs.

## Reproduction dense et limite ouverte

MÃªme scÃ¨ne, mÃªmes plafonds, mÃªmes 151 pas physiques et mÃªmes positions :

| Mesure | Avant | AprÃ¨s |
| --- | ---: | ---: |
| Pas de prÃ©vision cumulÃ©s | 24 576 | 1 219 |
| Pic de mÃ©moire retenue | 1 193 288 octets | 190 792 octets |
| VÃ©rifications de segments entre paires | 0 | 377 |
| Motif de refus de prÃ©vision | Budget Ã©puisÃ© | Conflit agents 2/1 |

Le conflit apparaÃ®t Ã  1,7581 s dans la prÃ©vision. **Le mouvement dense reste refusÃ©
Ã  2,5167 s** : la projection rÃ©active ne trouve pas de vitesse certifiÃ©e pour
l'agent 16. Ce lot amÃ©liore le diagnostic et Ã©vite du travail inutile ; il ne
clÃ´t pas la congestion, les destinations occupÃ©es ou PLAN-001. Aucun gain de
temps global n'est annoncÃ©.

`validation.zip` conserve la scÃ¨ne, les rapports avant/aprÃ¨s, le test rouge,
les validations et les expÃ©riences rejetÃ©es. Augmenter seulement les plafonds
rÃ©vÃ¨le le mÃªme conflit ; rÃ©duire naÃ¯vement l'horizon d'anticipation fait Ã©chouer
la foule plus tÃ´t. Ces essais ne sont pas dans le code livrÃ©.

Rejeu : `beyond-the-stars.editor-report.exe ground-admitted.json report.json 240`.
Les prÃ©visions Ã©chouÃ©es restent des refus explicites, jamais des succÃ¨s physiques.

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
