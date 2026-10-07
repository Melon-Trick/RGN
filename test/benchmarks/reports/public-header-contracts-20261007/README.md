# Douze contrats publics documentés

LINT-002 / ARCH-001, **7 octobre 2026**, référence `0b8f874c`.
Le garde documentaire global passe :**182 en-têtes publics et15 contrats de
stratégie**. Les douze refus antérieurs sont conservés dans le lot CBS public.
Ce garde contrôle présence documentaire et sections de stratégie explicites ;
il ne certifie pas toute la sémantique, SRP ou un scan global Clang-tidy.

## Périmètre et trois catégories

1. Revue des contrats propriétaires :six points d'entrée de compatibilité
   renvoient à leur propriétaire partagé sans second registre/pool/exécuteur.
   Les configurations route/lissage/driven gardent leurs valeurs et callbacks ;
   les setters ne valident pas, les consommateurs appliquent les contrats réels.
   Support physique partagé, refus atomiques et unités sont décrits. Les
   identités persistées restent protocolaires ;orientation XY indique son signe,
   ses unités, la promotion avant calcul et l'absence de tolérance ajoutée.
2. Garde CMake existant inchangé, passante Windows/Linux ;boucle documentée
   tools/test/development.py scope docs passante. Ce scope vérifie Git et diff,
   sans test natif ni build ;il n'est pas présenté comme une suite comportementale.
3. Les douze unités d'inclusion C++20 sont prétraitées avant/après sous Clang22,
   GCC Linux et GCC13 Windows :**36 paires de flux byte-identiques**, définitions
   de macros incluses (-dD), signatures et code conservés. Les SHA et commandes
   sont retenus. SOURCE_DATE_EPOCH=0 stabilise les macros temporelles de l'outil.
   Aucun mode, ABI, défaut, algorithme, quota ou stratégie de stockage changé.

Les benchmarks, Java et grandes campagnes géométriques ne sont pas répétés pour
ces commentaires. LINT-002 reste ouvert pour le scan statique courant des21
diagnostics/16 unités historiques ;ce vert documentaire ne remplace pas ce scan.
ARCH-001 et les limitations de PLAN-001 restent ouverts.

## Preuves et reproduction

evidence.zip contient les douze sources avant/après, commandes et SHA, unités
d'inclusion, logs de prétraitement, gardes et feedback de développement. Le
premier relevé est conservé ;la revue finale précise explicitement que les
builders ne valident pas leurs setters. Flux live Linux/tmp, artefacts terminés
copiés dans le dépôt ;manifest par entrée et archive, CRC/SHA Linux-Windows.
