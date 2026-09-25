# Prévision complète de lecture isolée — 25 septembre 2026

ABI 1.104 : 499 fonctions C, 46 configurations, dispatch de 4 024 octets.
`NavigationPlayback.schedule` déroule locomotion, actions externes et réceptions
sur une copie isolée. C++ et Java proposent la même configuration chaînée ; C
emploie un callback synchrone emprunté. Les modèles Java ne dupliquent pas la boucle
native. [Contrat et exemple](../../../../docs/action_trajectories.md).

## Résultats

- Quatre contrats ciblés passent en 3,43 s : prévision, Engine/corpus Recast,
  exécution d'actions réservées et franchissement des coutures de stockage.
- Quatre relectures avec une/deux actions, dans les deux sens : 143/143 et
  230/230 ticks, positions prévues et observées **strictement identiques** sous
  réservation. Les captures en cours d'action et après acquittement conservent
  le suffixe temporel et n'avancent jamais l'agent d'origine.
- Refus contrôlés : absence de modèle, rejet hôte, absence de support à la
  réception, freinage d'une action, quota épuisé et exception hôte. Aucun horaire
  partiel n'est publié. La physique du transfert de test est fournie explicitement
  par l'hôte : 4 m/s depuis la pose observée, puis réception inélastique.
- Corpus externe dungeon/nav_test/undulating : 540 comparaisons de routes
  inchangées, dont 480 routes et 60 refus ; 96 prévisions continues sont comparées
  à celles du contrôleur existant, avec élévations modifiées et deux directions.
- Profil minimal sans Ground : même contrat de prévision, réussi en 0,07 s.
- C/Java : cinq gardes ABI/configuration/parité, FFM, Spotless, Javadoc et publication
  locale passent. Dernier cycle bindings avec cache : 13,53 s. La capacité C est
  vérifiée avant tout callback ; exceptions Java transportées sans franchir l'ABI.
- clang-tidy passe après correction des includes directs. jscpd retrouve seulement
  les trois clones historiques d'imports Java (seuil zéro toujours refusé).
- Pas de nouvelle campagne globale ni de revendication de gain de performance.
  Les trois comparatifs précédents restent archivés dans le lot de routage ; ils
  n'évaluent pas le débit de ce nouveau prévisionneur.

Les échecs intermédiaires sont conservés : includes/types du nouveau code,
raccordement du dispatch Java manquant et mauvais code de refus de la nouvelle
boucle sur le corpus. Aucun seuil ni oracle n'a été relâché. L'inspection visuelle
a aussi conduit à corriger le modèle de test : il part de l'observation réelle
au lieu de rejoindre instantanément le départ nominal du lien.

## Reproduction

Compiler les cibles `beyond-the-stars.playback-schedule` et
`beyond-the-stars.engine-setup`, puis leurs tests CTest. Le premier exporte quatre
CSV dans le répertoire de build. Pour la figure :

```text
python tools/visualization/render_reservation_execution.py <build>/playback-double-forward.csv <output>.png --environment "Windows ARM64 · Release"
```

![Prévision et observation natives](playback.png)

Le graphe compare un modèle de test déclaré, pas une certification universelle
de saut/contact ni une mesure de fluidité humaine. La reprise automatique des
groupes Engine, le replan géométrique des actions, le freinage en action et les
autres intégrations PLAN-001 restent ouverts. Studio conserve son exécuteur hôte
existant ; cette API n'annonce pas de changement de son comportement.

L'archive inclut les résultats négatifs et positifs, commandes, CSV et manifeste
des sources. Le dépôt ne contient pas les binaires générés.
