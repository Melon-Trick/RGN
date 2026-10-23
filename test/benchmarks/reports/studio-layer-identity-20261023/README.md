# Identité persistée des couches — 23 octobre 2026

ARCH-001, base `743aea02`. `LayerDefinition::key` possède le nom de scène stable ;
`label` porte la présentation. Les codecs utilisent la clé, ImGui le libellé.
Les 22 anciennes clés, textes affichés, couleurs et visibilités initiales restent
conservés. Il s’agit d’un contrat de données, sans nouvel algorithme/exécuteur.
Le catalogue partagé reste l’unique propriétaire ; aucune façade `name` conservée.

Cinq catégories qualifiées :

1. Table et trois consommateurs : quatre comparaisons de tokens conservent les
   opérations et données, après expansion de la séparation key/label.
2. Contrat de vue : 22 clés littérales indépendantes, unicité et légendes/defaults.
3. Codec réel : 480 cas par OS, dix schémas, 46 configurations de visibilité et
   omissions/libellés inconnus ; chargement puis sauvegarde conservent les clés.
4. Consommateurs : 19 contrats Windows, desktop et commandes ImGui de cohorte ;
   18 Linux headless. Les 12 gardes du catalogue passent également.
5. Historique : 131 JSON par OS conservent chaque octet hors des neuf champs CPU
   existants ; 56 par OS sont intégralement identiques. Les sources, reçus et
   rapports bruts sont retenus dans l’archive avec leurs hashes.

Le SDK natif/C, Java et la configuration sont inchangés ; leurs suites générales
ne sont pas répétées. Aucun nouveau gain CPU/RSS ou succès collectif n’est annoncé.
La première tentative directe du garde utilisait le temporaire interdit de la
sandbox ; reprise avec scratch du workspace, puis CTest passant. Le contrat ne
prétend pas qualifier toutes les futures traductions ou toutes les scènes.

L’objectif remaining est repris à la demande utilisateur : causes RunFailure à
traiter ensuite, puis PLAN-001 dans l’ordre convenu. Le sous-périmètre CBS borné
reste acquis et les neuf grands refus Ground restent ouverts.

`python verify.py --current` contrôle les preuves et sources de ce lot.
