# Identité du voisin de la fixture Java — 21 septembre 2026

L'ajout du test spatial fait atteindre l'identité native `77` au Volume du test
historique d'archive. Ce test utilisait aussi `77` comme voisin supposé absent.
L'assembleur refuse correctement ce portail vers le même Volume ; le test de
rétention du loader échouait donc à cause de son ordre d'exécution.

La fixture crée désormais un second Volume, absent du chunk chargé, et utilise
son identité réelle. Les assertions du codec et du chargement restent intactes.
Aucun comportement de production ni seuil n'est modifié.

Preuves dans [evidence.zip](evidence.zip) : échec initial, reproduction instrumentée
`local=77 adjacent=77`, puis suite FFM complète réussie, Spotless et Javadoc.
Exécution Windows ARM64, JDK 25.0.3, bibliothèque de travail ABI 1.60 construite
sur `490c9a45`. Le lot spatial est distinct ; cette preuve ne clôt pas ARCH-001.
