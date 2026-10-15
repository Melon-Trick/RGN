from pathlib import Path
import json
import re
import shutil
import xml.etree.ElementTree as ET

OUT = Path(__file__).resolve().parent
ROOT = OUT.parents[1]
D = ROOT / 'test/benchmarks/reports/studio-reservation-timing-20261015'
assert json.loads((D / 'studio-regression.json').read_text())['passed']
xml = ET.parse(D / 'studio-tests.xml')
assert len(xml.findall('.//testcase')) == 111
assert not xml.findall('.//failure') and not xml.findall('.//skipped')
lint = json.loads((D / 'lint-results.json').read_text())
assert len(lint) == 10 and all(row['exit'] == 0 for row in lint)
replays = json.loads((D / 'replay-summary.json').read_text())
assert len(replays) == 20 and all(row['contract_passed'] for row in replays)
shutil.copy2(OUT / 'report-draft.md', D / 'README.md')
link = 'test/benchmarks/reports/studio-reservation-timing-20261015/README.md'
current = (
    'Ground : cadence Studio configurable, indépendante du pas physique ; adaptateur pur '
    'codec/runner/rapport/panneau, snapshots et schéma4. Les scènes1/2/3 omises gardent '
    'leur fenêtre1,67s :40/54 et14refus inchangés. Choix explicite0,05s×100=5s :42/54, '
    'trois arrivées gagnées à huit mais un timeout supplémentaire à seize ; aucun gain '
    'universel. 110/110Studio enregistrés et baseline164 passent,20replays dédiés '
    'dont18arrivées/deux refus attendus,108audits ; desktop compilé,sans session GUI '
    'interactive. Dix unités Clang strictes,SDK natif/C/Java et ABI1.126 inchangés ; '
    'aucun nouveau comparatif CPU. Les nouveaux documents prennent le défaut SDK0,05s, '
    'sans modifier les anciens. Prochaine action :profiler les refus à seize sous les '
    'paramètres explicitement retenus,puis causes partagées et capsules ; six variantes '
    f'natives sans gain rejetées. [Preuves et limites]({link}).'
)
qualification = (
    'Qualification automatisée Studio actuelle :110/110 enregistrés et24scènes Windows '
    'GCC13 Release,plus baseline164 ; aucun échec/skip ni délai modifié,desktop compilé, '
    f'sans session GUI interactive. [Quatre catégories]({link}). '
    'Les benchmarks et profils natifs restent les preuves datées du lot précédent, '
    'sans nouvelle mesure comparée dans ce lot Studio.'
)
for name in ('docs/HANDOFF.md', 'strat.md'):
    path = ROOT / name
    text = path.read_text(encoding='utf-8')
    start = text.index('Ground : placement terminal natif')
    end = text.index(' Les optimisations futures', start)
    text = text[:start] + current + text[end:]
    if name == 'docs/HANDOFF.md':
        start = text.index('Dernière qualification complète du Studio')
        end = text.index('CBS livré, ABI1.125', start)
        text = text[:start] + qualification.replace('](' + link, '](../' + link) + '\n' + text[end:]
        text = text.replace('](' + link, '](../' + link)
    else:
        text = text.replace('Consolidation du **14 octobre 2026**', 'Consolidation du **15 octobre 2026**')
        text = re.sub(r'Qualification automatisée Studio actuelle :.*?\n\nLe port Java',
                      qualification + '\n\nLe port Java', text, count=1, flags=re.S)
    path.write_text(text, encoding='utf-8')

path = ROOT / 'remaining.md'
text = path.read_text(encoding='utf-8')
start = text.index('- [ ] Résoudre les blocages Ground restants')
end = text.index('  Les neuf blocages locaux', start)
replacement = (
    '- [x] Exposer la cadence native de départ dans Studio, avec fenêtre en secondes,\n'
    '  snapshots et migration1/2/3 sans élargissement.110Studio et baseline164,\n'
    '  20replays dédiés,108audits,10unités strictes ; SDK/ABI inchangés.\n'
    f'  [Quatre catégories et limites]({link}).\n'
    '- [ ] Profiler les refus Ground à seize sous des paramètres utilisateur explicites,\n'
    '  puis améliorer une cause partagée des approches/attentes/ordre d’accès. Ancienne\n'
    '  fenêtre1,67s :40/54,14refus conservés ; choix5s :42/54,12timeouts,dont un\n'
    '  ancien succès perdu sous cette autre configuration. Six variantes natives\n'
    '  sans gain stable exclues ; aucun défaut SDK ou quota relevé.\n'
)
text = text[:start] + replacement + text[end:]
text = text.replace('Les chronos21/21 concernent le lot actuel, sans',
                    'Les chronos21/21 restent ceux du lot natif précédent, sans')
text = text.replace('[Preuves actuelles](test/benchmarks/reports/ground-arrival-subregions-20261015/README.md), [limites antérieures]',
                    f'[Preuves actuelles]({link}), [limites antérieures]')
path.write_text(text, encoding='utf-8')

path = ROOT / 'tickets.md'
lines = path.read_text(encoding='utf-8').splitlines()
for index, line in enumerate(lines):
    if line.startswith('| [PLAN-001]'):
        lines[index] = f'| [PLAN-001](debt.md#plan-001) | fonctionnalité | Partiel | CBS borné8/8,192arrivées ; placement natif ABI1.126 et cadence Studio partagée ;110Studio/24scènes,20replays dédiés,108audits,10unités strictes | Ancienne fenêtre40/54 inchangée ; choix5s42/54 avec12timeouts et un succès perdu sous autre configuration. Profiler les refus à seize puis causes partagées/capsules ; incrémental,formations,GPU partiels | [Qualification et limites]({link}), [périmètre CBS](docs/cbs_delivery_scope.md) |'
    elif line.startswith('| [EDIT-001]'):
        cells = line.split('|')
        cells[4] = '110/110Studio enregistrés,24scènes,desktop/headless compilés ; cadence exposée,persistée et migrée ;20replays dédiés '
        cells[6] = f' [Qualification actuelle]({link}), [diagnostic](debt.md#edit-001) '
        lines[index] = '|'.join(cells)
    elif line.startswith('| [ARCH-001]'):
        lines[index] = line.replace('| Partiel |', '| Partiel | Adaptateur pur Studio partagé codec/runner/rapport/panneau ;10unités strictes,baseline164,SDK inchangé ;', 1)
path.write_text('\n'.join(lines) + '\n', encoding='utf-8')

path = ROOT / 'debt.md'
text = path.read_text(encoding='utf-8')
start = text.index('Qualification automatisée Studio actuelle :')
end = text.index('\n\nLe panneau CBS', start)
text = text[:start] + qualification + text[end:]
start = text.index('## ARCH-001')
end = text.index('Placement terminal :', start)
text = text[:end] + (
    'Configuration Studio :adaptateur pur partagé dans scene,ancienne construction locale '
    'retirée ; dix unités Clang strictes et110Studio,baseline164,SDK/ABI inchangés. '
    'Les scènes anciennes gardent leur fenêtre ; les nouveaux documents prennent le défaut '
    f'natif0,05s. Autres préréglages et audit transversal restent ouverts. [Contrat]({link}).\n\n'
) + text[end:]
lines = text.splitlines()
for index, line in enumerate(lines):
    if line.startswith('| Foules locales Ground |'):
        lines[index] = f'| Foules locales Ground | Placement natif ABI1.126,cadence Studio indépendante ; ancienne fenêtre1,67s40/54 conservée ; choix5s42/54 avec12timeouts dont un ancien succès sous autre configuration.108audits,20replays dédiés,110Studio et10unités strictes. Profiler les refus à seize puis causes partagées ; réactif,capsules,corps inclinés/mixtes ouverts ; six variantes natives rejetées | [Preuves actuelles]({link}), [placement](test/benchmarks/reports/ground-arrival-subregions-20261015/README.md) |'
path.write_text('\n'.join(lines) + '\n', encoding='utf-8')
