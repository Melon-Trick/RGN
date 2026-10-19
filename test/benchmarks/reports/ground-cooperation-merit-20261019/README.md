# Coopération locale : critères et état des prévisions

19 octobre 2026 — PLAN-001 / KIN-001 / ARCH-001. **Diagnostic, aucune clôture**.
Référence avant coopération `bc783ac5`, version livrée `d74fbc0f`, suivi `bbd57669`.
Ce lot ne modifie pas la production. Les propositions compilées restent privées ;
la préservation ciblée du rollout est encore en validation dans le worktree.

## Résultat et décision

La première divergence est observée sans changer les faits natifs hors CPU : deux
transactions en 141 pas sur le passage inversé, puis 197 sur une capsule lente
complète en 1357 pas. La projection sur la préférence peut accepter un dépassement
ou une erreur latérale accrue. La seconde paire dense fait passer l'erreur carrée
du partenaire de 0 à 0,001076073 ; ce même mécanisme est également présent dans les
petites capsules résolues. Imposer une erreur individuelle non croissante supprime
ces gains : cette règle seule ne répare pas la coordination.

Le rollout commun modifie sa capture empruntée. La preuve dédiée observe freinage
`false→true`, référence restante `3→0` et délai `0,05→0`. Restaurer seulement les
propositions de freinage/détour ne préserve pas l'entrée du rollout mutable.
La restauration ciblée du rollout préserve ces champs et la commande suivante ;
sa qualification complète est distincte du présent diagnostic.

## Hypothèses finies conservées

Chaque ligne rejoue les mêmes 24 capsules plus un passage inversé observé pendant
1800 pas. Les 175 rapports gardent leurs audits physiques sûrs. Un garde vert sur
le dernier cas signifie seulement aucune arrivée/fin individuelle du parent perdue
à durée égale ; le verdict natif reste `failed`.

| Proposition privée | Capsules réussies /24 | Garde individuel du passage inversé |
| --- | ---: | --- |
| Réduction de l'erreur totale, projection conservée | 20 | rouge |
| Erreur de chaque partenaire non croissante, deux orientations | 20 | rouge |
| Restauration des seules propositions | 24 | rouge |
| Risque instantané de checkpoint, restauration partielle | 20 | vert |
| Risque observé + instantané, restauration partielle | 20 | vert |
| Restauration de toutes les propositions et du rollout | 24 | rouge |
| Risque observé + instantané et restauration complète | 24 | vert |

La dernière combinaison passe uniquement ces 25 cas. L'extension 93 a été
interrompue avant copie complète : aucun résultat 93/93 n'est retenu. Le prototype
lit les réglages de chaque acteur depuis un fichier de fixture ; aucune variable
d'environnement ni API de ce prototype n'est livrée dans le moteur. Les essais
d'intégration et leurs échecs restent dans l'archive, sans qualification globale.

## Neuf grands scénarios à durée égale

Une campagne distincte conserve les scènes exactes contre-courant/passage/îlot,
ordres direct/inverse/mélangé : neuf scènes × quatre rôles, 1800 pas chacun,
watchdog 120 s inchangé et deux workers. Les quatre rôles sont le parent,
la version livrée, la restauration du rollout seul et la restauration totale.

Les faits natifs hors champs CPU explicites sont identiques entre livré et
rollout seul dans **9/9**. La restauration totale perd des réussites individuelles
face au livré dans **9/9** : elle est rejetée malgré ses capsules et tests verts.
Tous les verdicts restent `failed`. Les neuf grands flux demeurent ouverts.

Les 36 audits physiques sont conservés : 26 via l'oracle de capsules à axes
verticalement superposés, dix via l'oracle sphérique 3D existant. Ce dernier est
applicable car leur hauteur est exactement le diamètre. Les dix refus initiaux
de l'oracle restreint sont gardés : les dérives Z ne prouvent pas la superposition
d'axes de longueur nulle. Aucune projection XY ni tolérance nouvelle ne les masque.

## Préservation ciblée encore proposée

Le helper RAII compose la transaction de suivi existante et restaure le freinage
avant le moniteur/cursors. Sous route stable, sauvegarde/restauration prennent
O(1) temps et mémoire de pile, sans allocation, copie de route, callback ou
libération de dernier propriétaire. Le rollout, ses allocations et ses requêtes
gardent leurs coûts et budgets. Aucun gain CPU n'est revendiqué.

Preuves déjà retenues, sans annoncer l'intégration : test maintenu rouge sur
l'archive livrée puis vert sur la substitution ciblée ; huit scénarios supplémentaires
de mode/annulation et continuation, 6 contrats Windows, quatre contrôles stricts
Clang/tidy. Par plateforme, 108 replays conservent 768 arrivées et tous leurs faits
natifs hors CPU : 24 historiques, 36 maintenus, 48 variantes de cartes. Le Linux
utilise l'archive privée contrôlée ; Windows utilise le rapporteur proposé compilé.
Build Linux, consommateurs élargis, publication et protection de performance
ne sont pas qualifiés par ces seuls résultats.

## Preuves et suite

[Qualification bornée](qualification.json), [manifest vérifié](manifest.json),
[rapports, sources privées, recettes et traces](evidence.tar.xz).
Les binaires non portables ne sont pas archivés ; leurs identités et celles des
sources sont retenues. Les liens locaux `/tmp` des anciennes recettes peuvent
nécessiter de reconstruire les substitutions à partir des références enregistrées.

Images natives inspectées :
[restauration totale rejetée](all-proposals-rejected.png),
[checkpoint privé, périmètre fini](checkpoint-private-finite.png),
[rollout seul, faits conservés](rollout-input-preserved.png).
Axes identiques par paire ; rouge : acteur perdant une arrivée ou une fin,
gris : autres trajectoires ; rond : fin observée, croix : état non terminal.

Prochaine action : terminer la qualification de la seule préservation du rollout,
puis traiter coordination et accès spatial par les contrats partagés. Les critères
locaux de vitesse/checkpoint ne constituent pas une preuve de progression future.
Conserver quatre petits refus résolus, réussites individuelles, ordres, quotas,
refus exacts CBS, et la parité C++/C/Java/Studio à qualifier sous ARCH-001.
