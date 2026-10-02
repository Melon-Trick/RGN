# Stabilité des tables X — 2 octobre 2026

clang-format 22 regroupait les appels X de la liste Vulkan puis augmentait leur
indentation à chaque passage. Le contrôle refusait sa propre sortie.

La convention déclare X comme macro de statement ; la liste place une entrée
par ligne. Les 55 noms ordonnés sont strictement identiques et la seconde sortie
du formateur égale la première. Déclaration et validation du loader utilisent
toujours la même table, sans nouveau branchement ni suppression de fonction.
Ce contrôle de source ne constitue pas une qualification Vulkan matérielle.
