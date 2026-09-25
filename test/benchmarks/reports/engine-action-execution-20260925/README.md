# Actions externes réservées dans Engine — 25 septembre 2026

ABI 1.101 : 493 fonctions C, 46 configurations. `updateAction` accepte une
proposition physique hôte pour une action en attente et vérifie le segment entier
contre le binding de réservation existant. Les refus conservent horloge et
acquittement ; les callbacks à effets réels sont refusés avant leur factory.

- Deux parcours composites dans les deux sens reproduisent exactement les poses,
  vitesses et états du parcours hôte sans réservation. Les tests couvrent les
  propositions hors réservation, identités périmées, polling sans avancement,
  réception avec contact et refus d’un callback avant invocation.
- 9/9 contrats actions/ABI et suite Java FFM/check/Spotless/Javadoc/publication :
  25,43 s. Java vérifie aussi l’admission sur les actions Ground existantes.
- 10 consommateurs historiques passent, dont les corpus Recast Studio et les
  formations. Le nouveau test complémentaire passe après correction de son
  horloge monotone et de ses includes ; les premiers échecs sont conservés.
- Profil minimal : 3/3, dont le même parcours Engine. clang-tidy ne relève plus
  de diagnostic dans les unités modifiées ; `tidy-test-final.log` remplace le
  résultat initial du nouveau test. Les trois clones d’imports Java historiques
  demeurent : le seuil jscpd zéro reste refusé.
- Les deux comparatifs `kinematic-pathfinding` et `trajectory` passent contre
  la référence conservée `209a4af3`, avec contrôles référence et seuils inchangés.
  Ils ne constituent pas une campagne globale ni un benchmark de groupe d’actions.

L’hôte valide physique/terrain avant soumission puis applique l’état complet après
admission. Le pas d’acquittement conserve la pose observée ; le support reste
validé par la politique d’action. Les scènes du nouveau contrat sont synthétiques,
les anciens contrats Recast sont rejoués séparément. La figure vient du CSV natif
du contrôle de locomotion historique, sans action : même vitesse, accélération et
jerk après admission. Les oscillations de freinage préexistantes restent visibles.

La prévision automatique Engine des actions, les reprises géométriques, le freinage
pendant une action, les intégrations fines incrémentales/flow fields, les formations
physiques/CBS et le GPU restent ouverts. PLAN-001 n’est pas clos.

![Locomotion réservée](reservation-execution.png)
