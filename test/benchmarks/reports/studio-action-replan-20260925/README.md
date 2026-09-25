# Reconstruction Studio avec actions — 25 septembre 2026

Le runner partagé graphique/headless accepte la reconstruction avant engagement
et après réception d'une action. Il préserve pose, vitesse, accélération, temps et
compteurs. Une édition incompatible ne remplace pas la scène active. Aucun
changement ABI ; les actions engagées restent protégées du remplacement géométrique.

## Preuves

- Nouveau contrat sur `ladder-loading-dock` et `parkour-islands`, aller/retour :
  reconstruction en mouvement, refus d'un obstacle superposé, édition distante,
  reconstruction après réception, arrivée au repos avec audits de corps/contact.
- Le même test échoue sur les sources précédentes, à l'autorisation de reprise
  avant engagement. Échec conservé ; correctif restauré puis test réussi (0,22 s).
- Formations, actions réservées, continuation, dynamique, corpus de reconstruction
  externe passent ensemble (33,94 s) ; worker Studio séparément (9,02 s).
- Trois unités modifiées passent clang-tidy. Éditeur graphique et headless compilés.
  Aucune session GUI interactive n'est revendiquée.
- La campagne complète précédente reste **228/228** ; les contrôles de ce lot
  sont ciblés, sans revendication de campagne complète 229/229 ni mesure de gain.

![Quatre routes après reconstruction](catalog.png)

Les rapports montrent la dernière génération géométrique ; les traces antérieures
ne sont pas superposées à une autre géométrie. Temps et compteurs cumulatifs sont
conservés (une action échelle, trois actions parkour). Images issues des JSON natifs.

Rejeu : compiler `beyond-the-stars.editor-action-continuation-tests`, puis CTest
`-R editor-action-continuation`. L'archive contient rapports JSON, commandes,
échec avant correction, succès après correction et empreintes des sources.
Freinage pendant une action, modèles dynamiques composés, arbitrage composite et
les autres intégrations PLAN-001 restent ouverts.
