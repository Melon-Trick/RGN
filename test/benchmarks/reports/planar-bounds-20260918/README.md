# Bornes planes Java — 18 septembre 2026

`Bounds3` imposait une épaisseur positive sur les trois axes, contrairement à
`Aabb::valid()` en C++. Cela empêchait notamment de décrire une tuile Surface
plane et de lire certaines bornes natives sans leur inventer une épaisseur.

Le type partagé accepte désormais des coins ordonnés, y compris plans et points.
`VolumeConfig` conserve explicitement la contrainte d'épaisseur positive du
constructeur natif de Volume. Le contrat de valeurs couvre bornes inversées,
point, plan et refus de construire un Volume plat.

L'[archive](evidence.zip) conserve l'échec du constructeur Java avant correction
et le passage FFM complet avec le consommateur Surface. L'ABI native ne change
pas dans ce correctif de valeur. Les essais du port Surface sont suivis séparément.
