# Service privé : arrêt sélectionné avant l’unique admission

ARCH-001/KIN-001 — 2 novembre 2026 ; parent `053ebcd34`.

Le préparateur Service conservait `GroundTrackingChoice::stopping` mais rendait
ensuite un refus. Il compose maintenant ce choix avec le préparateur d’arrêt
existant dans le même callback, avant toute admission native. Même continuation,
capture, ledger, suffixe certifié et lease non déplaçable fournie par la frame.
Le corps ordinaire indisponible/refusé n’est ni publié ni relancé ; le choix
typé et son travail payé restent conservés. La somme des comptes de modèle
retournés est contrôlée avant publication de l’origine. Aucun World emprunté
ou appliqué dans ces producteurs, aucune nouvelle autorité.

## Témoin et validation

La référence est le dernier contrat de branche archivé du lot précédent, dont
les six entrées C++ enregistrées correspondent aux sources courantes avant
édition. Archive et empreintes vérifiées ; pas de rebuild ou copie de binaire
de référence. Le descripteur `reference.json` conserve son origine.

Le témoin rouge Linux ajoute les sorties de lease au constructeur et raccorde
la régression, en gardant exactement le corps de sélection du parent. Le vrai
consommateur est reconstruit : compilation réussie puis échec du seul CTest sur
« selected retained stop is admitted by the SAME Service callback », après
préfixe physique mobile et choix d’arrêt sous cause workLimit. Le journal,
les sources négatives et leur provenance restent dans l’archive.

Après composition : un seul CTest `rgn.lab-physics-branch` par OS via
`tools/test/development.py --scope lab-physics-branch`, arbres configurés
réutilisés.30 nouveaux cas/cinq catégories, trois échelles et deux orientations.
Six parcours appliquent un préfixe puis72 pas d’arrêt ;24 autres refusent après
un vrai préfixe mobile.462 nouvelles applications par OS :30 de suivi et432
d’arrêt. La réservation du tube entier est conservée, sans remplacement par frame.

Le scope de quota de fixture laisse exactement la réserve d’arrêt existante
disponible. Le suivi rencontre son refus typé avant de dépenser cette réserve,
puis son propriétaire choisit le suffixe déjà acquitté. Après le premier pas
d’arrêt, le même producteur conserve l’exécution sans nouveau fit de suivi.
Les quatre autres catégories gardent réservation périmée, source modifiée,
gate hôte et quota épuisé : aucune application/acquittement fictif, aucun
élan effacé ou crédit remboursé. Un seul callback de producteur et une seule
invocation du Service sont vérifiés par frame.

Les sorties antérieures de branche sont exactement conservées :11400 lignes
par OS, dont les54 cas explicites du lot précédent. La branche finale est
identique au candidat. La revue relève initialement une complexité32 dans
la fixture ; scopes de travail et assertions de sélection sont extraits en
responsabilités distinctes, seuil25 conservé, puis le seul contrat est rejoué.
Quatre décisions finales strictes/cognitives propres, reliées par empreinte
aux sources réellement reconstruites. Aucun autre contrat/CLI/CSV n’est annoncé
comme exécuté dans ce lot.

## Contrat et limites

O(1) propre au dispatch, comptage et stockage de faits/origine, plus le replay
O(H) existant pour H commandes. Backend, support, callbacks, allocations et
libérations gardent leurs coûts ; aucune optimisation ou amélioration CPU
annoncée. Défauts, budgets et ports publics C++/C/Java/Studio inchangés.

L’arrivée différée reste typée sans stratégie de remplacement dans cet adaptateur.
Le repos réellement observé hors du but n’est ni arrivée logique, ni contrat de
parking indéfini. Arrivée composée, parcours complet, dense, enveloppe physique
continue et ports restent ouverts ; `remaining` reste128/222,11 tickets actifs.

Scratch dédié16MiB, sorties terminées compressées et vérifiées. Copies de CSV
non exécutées retirées du collecteur ; aucune qualification déduite de leur
présence. Archive relue avant retrait du seul scratch, arbres configurés et
référence conservés. `storage.json` rapporte les mesures et la portée limitée
du contrôle Linux final. Exécuter `python -B -X utf8 verify.py` dans ce dossier
pour vérifier les preuves retenues.
