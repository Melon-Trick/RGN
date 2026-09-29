# Frontières par résolution d'include — ARCH-001

Le garde CMake résout les chemins relatifs et les noms locaux avant d'appliquer
les propriétaires et dépendances déjà déclarés. Un chemin relatif ne permet
plus de contourner une frontière de module ni d'exposer un header privé dans
l'API publique. Les includes système et tiers restent distincts.

Six tests Python couvrent dix configurations CMake : accès interdit relatif,
nom local avec racine privée, dépendance autorisée, fuite public/privé, fichier
propriétaire introuvable et includes externes. Ils passent ; les configurations
réelles `native-dev` et `native-minimal` passent également. Voir les trois logs
et [validation.json](validation.json).

Rejeu : `python tools/test/test_native_include_architecture.py`, puis configurer
les profils natifs utilisés. Le runner Python global découvre ce test.
Le garde analyse les includes explicites, pas les macros du préprocesseur ni
toutes les expressions du compilateur ; ce lot ne certifie pas toute l'architecture.
