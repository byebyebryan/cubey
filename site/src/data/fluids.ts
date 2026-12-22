import { byId, entryPath } from './catalog';

export type Topic = 'flow' | 'depth' | 'viscosity' | 'curl' | 'buoyancy' | 'combustion' | 'expansion';
type SceneId = 'smoke-2d' | 'smoke-3d' | 'fire-2d' | 'fire-3d' | 'explosion-2d' | 'explosion-3d';

export interface Lesson {
  topic: Topic;
  title: string;
  question: string;
  description: string;
  sections: Record<string, string>;
  scene: SceneId;
  legacy?: string;
  parent?: { topic: Topic; section: string };
}

// Array order is reading order. Optional studies branch off their parent.
export const lessons: Lesson[] = [
  {
    topic: 'flow', title: 'Flow', question: 'How does fluid move on a grid?',
    description: 'Follow a speck of dye, watch velocity carry itself and see how pressure balances the flow through each cell.',
    sections: { advection: 'Advection', source: 'Sources & forces', pressure: 'Pressure projection', carry: 'Carry the dye', plume: 'Plume film', viscosity: 'Viscosity', 'navier-stokes': 'Equations' },
    scene: 'smoke-2d', legacy: 'smoke-2d',
  },
  {
    topic: 'depth', title: 'Flow in 3D', question: 'How can all four arrows point out?',
    description: 'Turn one cell of a smoke plume to find the missing flow. Follow all six faces through nine simulation steps.',
    sections: { cell: 'Turn the grid', balance: 'Nine steps', numbers: 'The six values', method: 'The calculation' },
    scene: 'smoke-3d', parent: {topic: 'flow', section: 'pressure'},
  },
  {
    topic: 'viscosity', title: 'Viscosity', question: 'How far does the motion spread?',
    description: 'Watch viscosity spread motion across rows and compare it with local damping, one step at a time.',
    sections: { viscosity: 'Compare the rows', 'viscosity-explained': 'The calculation' },
    scene: 'smoke-2d', legacy: 'smoke-2d/viscosity', parent: {topic: 'flow', section: 'viscosity'},
  },
  {
    topic: 'curl', title: 'Curl', question: 'How does a plume curl?',
    description: 'Follow two specks of dye, find local spin in a rising plume and see how the simulation reinforces its small rolls.',
    sections: { 'spin-center': 'Two specks', curl: 'Curl in the plume', 'confinement-grid': 'Confinement', prediction: 'Test the idea', confinement: 'Compare the rolls' },
    scene: 'smoke-2d', legacy: 'smoke-2d/spin',
  },
  {
    topic: 'buoyancy', title: 'Buoyancy', question: 'What makes warm air rise?',
    description: 'Warm a patch of still air. Compare two simulations, then step through buoyancy, pressure and advection on a small grid.',
    sections: { start: 'A warm patch', 'first-step': 'The first arrow', calculation: 'The calculation' },
    scene: 'fire-2d', legacy: 'fire-2d',
  },
  {
    topic: 'combustion', title: 'Combustion', question: 'What keeps a flame burning?',
    description: 'Compare fuel, temperature and burning in one plume. Follow a patch as it cools, then see what happens when the fuel supply stops.',
    sections: { start: 'The burner', reaction: 'Which cells can burn?', cutoff: 'After cutoff', calculation: 'The calculation' },
    scene: 'fire-2d', legacy: 'fire-2d/combustion',
  },
  {
    topic: 'expansion', title: 'Expansion', question: 'Why does a fireball spread out?',
    description: 'Compare lift alone with a brief expansion. Follow the flow from one expanding cell to the open edges of the grid.',
    sections: { start: 'The pulse', outflow: 'Net outflow', calculation: 'The calculation' },
    scene: 'explosion-2d', legacy: 'fire-2d/expansion',
  },
];

interface Film {
  id: SceneId;
  family: 'Smoke' | 'Fire' | 'Explosion';
  name: string;
  cue: string;
  primary: Topic;
  secondary: Topic;
  controls: string;
}

export const films: Film[] = [
  {
    id: 'smoke-2d', family: 'Smoke', name: 'Bowed Plumes',
    cue: 'Watch amber and cyan twist together. The disc shows through the thin tails.',
    primary: 'flow', secondary: 'curl',
    controls: 'Space pauses. R restarts the two wakes. D cycles through the six field views.',
  },
  {
    id: 'smoke-3d', family: 'Smoke', name: 'Bowed Plumes',
    cue: 'Watch cyan roll across the amber plume. Turn the frozen fold to see where the amber went.',
    primary: 'curl', secondary: 'flow',
    controls: 'Press Space to pause. Drag to orbit, press V for a quarter turn or scroll to zoom. D changes the field. R restarts the plumes.',
  },
  {
    id: 'fire-2d', family: 'Fire', name: 'Last flame',
    cue: 'Hot air makes the blue slats shimmer. Watch the last curl lift away.',
    primary: 'combustion', secondary: 'buoyancy',
    controls: 'Press Space to pause, D to change the field and V to toggle fuel. Set Last feed to zero for a continuous flame. R restarts the burner.',
  },
  {
    id: 'fire-3d', family: 'Fire', name: 'Rolling flame',
    cue: 'Two feeds take turns. Follow a bright roll until the flame fades and only smoke keeps rising.',
    primary: 'combustion', secondary: 'buoyancy',
    controls: 'Drag to orbit. Use the wheel to zoom, Space to pause and D to cycle through the fields. R restarts the burner. Select Plain sky under Rendering to see the sky that lights the smoke.',
  },
  {
    id: 'explosion-2d', family: 'Explosion', name: 'Rolling cap',
    cue: 'The flash fades. Smoke rolls over the rim and rises above the ridgeline.',
    primary: 'expansion', secondary: 'buoyancy',
    controls: 'Press Space to pause and D to change the field. For the arrow study, select Comparison and press R to restart. Toggle expansion with V, then press R to repeat the run.',
  },
  {
    id: 'explosion-3d', family: 'Explosion', name: 'Two bursts at dusk',
    cue: 'Watch the second burst enter the wake of the first. The rising air pulls it up through the gap.',
    primary: 'expansion', secondary: 'curl',
    controls: 'Drag to orbit, use Space to pause and press R to replay. Select Plain sky under Rendering to restore the sharper horizon. In the recording, the source shuts off after the second burst.',
  },
];
export const chapters = lessons.filter(l => !l.parent);
export const lesson = (topic: Topic) => lessons.find(l => l.topic === topic)!;
export const lessonPath = (topic: Topic, from?: SceneId) => `/lessons/fluids/${topic}/${from ? '?from=' + from : ''}`;
export const legacyPath = (l: Lesson) => `/demos/simulation/${l.legacy}/`;
export const scenePath = (id: SceneId) => entryPath(byId[id]);
export const groups = ['Smoke', 'Fire', 'Explosion'].map(name => films.filter(f => f.family === name));
export const water = ['water-2d', 'shallow-water', 'water-3d'].map(id => byId[id]);
