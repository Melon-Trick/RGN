# Stratégie de refonte

Source de vérité : [cahier des charges](cahier_des_charges.md), version de travail
du 3 novembre 2026. Repartir de zéro est décidé ; la future architecture ne l’est pas.

1. Supprimer l’ancien moteur et ses bindings maintenant, avec leurs inscriptions
   de build/CI et outils obsolètes ; conserver seulement les matériaux utiles.
2. Définir ensemble un petit noyau, ses règles de développement, le support et
   les bindings. Comparer les choix avec trois sources pertinentes chacun.
3. Choisir une tranche verticale minimale et ses critères mesurables avant code.
4. Élargir seulement après validation ciblée ; retirer les chemins remplacés.

Priorités produit : navigation multi-agent naturelle, mouvements hôtes,
configuration commune et par profil, registries, mémoire réduite et très longue
distance. Minecraft sert de premier hôte ; le kernel reste générique C++.
Studio et FlameGraph restent utiles mais ne définissent pas l’architecture native.

Ni CBS, ni l’ancienne ABI, ni le graphe de modules, ni le framework de cinq rôles
ne sont des obligations de la refonte. Les garanties utiles seront exprimées
dans les contrats minimaux décidés avec l’utilisateur. Pas de nouveau runtime
avant ces décisions ; pas de refonte générale du support par anticipation.
