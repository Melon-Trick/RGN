# ARCH-001 / PLAN-001 — certificat des extrémités fixes CBS

`cbs/fixed_endpoints.h` porte le calcul géométrique pur qui prouve une
incompatibilité initiale commune aux routes, ou un conflit de buts exacts
maintenus. Les catalogues à région de destination gardent leur capacité de
choisir des terminaux différents. Le scheduler compose le service, comptabilise
le témoin et publie le même refus `noPath`. Aucune allocation, mutation d'entrée
ou rétention de callback ; les paires gardent ordre et coût de contrôle.

**Absence de ce témoin ne certifie pas les trajectoires mobiles.** Le prédicat
commun reste nécessaire. Préparation **97 → 86**, kernel cohérent **12** ;
A11 reste ouvert sur capture, admission de recherche et services géométriques.
Il s'agit d'un contrat de calcul, sans nouveau mode public ni changement d'ABI.

## Validation Linux Clang 22 Release

- **10/10** CBS ciblés. Dix-huit variantes échelles 0,125/1/1 024 × trois axes
  × ordre des agents, avec translation : identité/temps du témoin, priorité de
  l'initial à temps zéro, holds. Régressions distinctes de région variable,
  trajectoires se croisant sans conflit d'extrémité, tangence avec marge,
  annulation propagée, six paires claires et sortie anticipée à la deuxième.
- **17/17** CBS/Recast Dungeon/Undulating, routes fixes/catalogues, éditions et
  deux sens ; **35/35** coordination et Java FFM/Spotless/Javadoc/publication
  locale. Les onze refus d'allocation ordinaire et contrôles de publication
  atomique/cancellation restent dans ces consommateurs historiques.
- **6/6** cartes Studio à deux workers ; Volume isolé **139,730 s**, timeout
  original 240 s. Douze scènes / 36 arrivées, huit refus distincts de graphe fin
  au quota original 65 536 ; scénarios et rapports bruts conservés.
  La [preuve visuelle des cartes](../studio-coordination-maps-20261003/README.md)
  décrit ces mouvements inchangés ; aucun nouveau comportement annoncé.
- Clang-tidy strict propre dans les deux unités ; inventaire AST au seuil zéro,
  sans nouveau seuil accepté. Gardes produit, imports Java, IDE et diff propres.
- Équivalence lexicale : ordre/charge des paires, rayons/marge, distances,
  prédicats et identité/temps identiques après adaptation de paramètres et
  résultat. Préfixe capture/mémoire/validation/temps et queue capacité/oracles/
  recherche/sortie inchangés. Revue du refus publié une seule fois par le caller.

## Comparatif contrôlé

Référence `161ffcd9`, binaire et source préservés avant extraction ; copie WSL
sur `c738208c` avec les deux lots de sortie appliqués. Quatre sources candidates
LF hashées séparément, dépendances inchangées de la référence, configuration et
producteurs retenus. Reconstituer depuis la référence avec les sources archivées.

Huit alternances référence/candidat/contrôle, un warmup, profil historique
10 % / 5 ms : **41 métriques exactes sur 26 logs**, catalogues physiques
2/16/64/128 dans les deux sens. Processus **1 125,06 → 1 119,44 ms** ;
natif avec lancement **1 079,30 → 1 070,55 ms**, MAD **9,35 / 8,19 ms**.
Gardes et contrôles référence bidirectionnels **passed** ; aucune accélération
générale revendiquée sur cette variation compatible avec le bruit.

Les deux catalogues Volume 24 restent refusés au million de contrôles.
Les [critères et sources CBS](../../../../docs/cbs_scalability.md) guident les
expériences ultérieures, sans changement de quotas ou exception de fixture.
Cette qualification ciblée ne remplace pas l'audit architectural global.

`evidence.zip` : 173 entrées, 2 108 880 octets,
SHA-256 `126a2f3bac9688ce90583b8092248b007a2eb84744d52d030b2d55163f87e073`.
Logs, sources, référence et producteurs conservés ; le manifeste vérifie chaque
taille/hash, puis le contenu de l'archive est relu.
