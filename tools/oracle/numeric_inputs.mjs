// The tool's own fixed-seed integer generator, the operand pools, and how a primitive's parameters are filled from
// them, for each generic group of the numeric vectors (numeric decisions 31 and 33). No upstream is consulted here.
import {around} from './double_bits.mjs';
import {POSITIVE_NUMBERS} from './format_writer.mjs';
import {fusionDiffers} from './numeric_fusion.mjs';

/** The 39 values of oracle decision 26: NaN, the 19, and the 19 negated. */
const HOSTILE = [NaN, ...POSITIVE_NUMBERS, ...POSITIVE_NUMBERS.map(value => -value)];
const BOUNDARY_COUNT = 64;
const FUSION_COUNT = 64;
const RANDOM_COUNT = 256;
const ATTEMPTS = 1000;
/** What fills the slots a hostile vector leaves alone: distinct, so that rays and rings are not degenerate. */
const BASE_SLOTS = [2, 3, 5, 7, 11, 13, 17, 19, 23, 29];

/** The integers from `first` to `last`, both included. */
export const range = (first, last) => Array.from({length: last - first + 1}, (_unused, i) => first + i);
/** The lengths of the rings and spans of a boundary vector. */
const BOUNDARY_LENGTHS = range(0, 4);
const cycleLengths = () => {
    let at = 0;
    return () => BOUNDARY_LENGTHS[at++ % BOUNDARY_LENGTHS.length];
};

const BOUNDARY_BASES = [
    1, 2, 3, 0.5, 1 / 3, ...around(1), ...around(1e-8), ...around(1e-6), ...around(2 ** -50), ...around(2 ** -52),
    2 ** -53, Infinity,
];
/** What a boundary vector's operands are drawn from: both zeros, and each base positive and negated. */
const BOUNDARY_POOL = [0, -0, ...BOUNDARY_BASES, ...BOUNDARY_BASES.map(value => -value)];

/** FNV-1a, so that each group draws from a stream of its own and no group's draws move another's. */
export function seedOf(text) {
    let hash = 0x811c9dc5;
    for (const character of text) hash = Math.imul(hash ^ character.codePointAt(0), 0x01000193);
    return hash >>> 0;
}

/** Mulberry32, with the draws made from it that the groups need. */
export function makeGenerator(seed) {
    let state = seed >>> 0;
    const view = new DataView(new ArrayBuffer(8));
    const word = () => {
        state = (state + 0x6d2b79f5) >>> 0;
        let mixed = Math.imul(state ^ (state >>> 15), state | 1);
        mixed ^= mixed + Math.imul(mixed ^ (mixed >>> 7), mixed | 61);
        return (mixed ^ (mixed >>> 14)) >>> 0;
    };
    const below = count => word() % count;
    /** 53 random bits as a double in [0, 1). */
    const fraction = () => {
        const high = word() >>> 5;
        const low = word() >>> 6;
        return (high * 2 ** 26 + low) / 2 ** 53;
    };
    return {
        word,
        below,
        chance: probability => word() / 2 ** 32 < probability,
        pick: list => list[below(list.length)],
        /** Uniform in [-1, 1). */
        unit: () => fraction() * 2 - 1,
        /** Any sign, any normal exponent, any fraction: every binade is as likely as any other. */
        anyBinade: () => {
            const high = word();
            const low = word();
            const exponent = 1 + below(2046);
            view.setUint32(0, ((high & 0x800fffff) | (exponent << 20)) >>> 0);
            view.setUint32(4, low);
            return view.getFloat64(0);
        },
        /** A full 53-bit fraction in [1, 2) with a random sign: its products round. */
        fusion: () => (word() % 2 === 0 ? 1 : -1) * (1 + fraction()),
        /**
         * Gives, in turn, the four operands of two pairs, each pair to be summed and scaled by 2^-52 and the two
         * results added. One pair, either at random, lies in the lowest 40 binades, so that its product lands in the
         * subnormals and rounds. The other's product is exact and in the binade from 2^-1021, whose unit is twice the
         * subnormals': a fused sum of the two can round differently there, which it cannot where the whole sum is
         * subnormal.
         */
        underflowingPairs: () => {
            const queued = [];
            const low = () => (word() % 2 === 0 ? 1 : -1) * (1 + fraction()) * 2 ** (-1022 + below(40));
            const high = () => (1 + fraction()) * 2 ** -970;
            return () => {
                if (queued.length === 0) {
                    const [first, second] = word() % 2 === 0 ? [low, high] : [high, low];
                    queued.push(first(), first(), second(), second());
                }
                return queued.shift();
            };
        },
    };
}

const argumentsFrom = (params, context) => params.map(kind => kind.take(context));
const contextOf = (next, ringLength = () => 3, listLength = () => 2) => ({next, ringLength, listLength});

function slotCount(params) {
    let count = 0;
    argumentsFrom(params, contextOf(() => count++));
    return count;
}

/** Every tuple for up to two slots, and for more each value in each slot and in all at once (decision 31). */
function hostileTuples(slots) {
    if (slots === 1) return HOSTILE.map(value => [value]);
    if (slots === 2) return HOSTILE.flatMap(first => HOSTILE.map(second => [first, second]));
    const base = Array.from({length: slots}, (_unused, i) => BASE_SLOTS[i % BASE_SLOTS.length]);
    return [
        ...base.flatMap((_unused, slot) => HOSTILE.map(value => base.with(slot, value))),
        ...HOSTILE.map(value => base.map(() => value)),
    ];
}

const accepted = primitive => args => primitive.inDomain === undefined || primitive.inDomain(...args);

function hostileArguments(primitive) {
    return hostileTuples(slotCount(primitive.params))
        .map(values => {
            let at = 0;
            return argumentsFrom(primitive.params, contextOf(() => values[at++]));
        })
        .filter(accepted(primitive));
}

/** Draws arguments until `count` are in the primitive's domain and satisfy `suits`, and fails if that is out of reach. */
function drawArguments(primitive, count, context, adapt = args => args, suits = () => true) {
    const drawn = [];
    for (let attempt = 0; drawn.length < count; attempt++) {
        if (attempt >= ATTEMPTS * count) throw new Error(`${primitive.name}: no arguments in its domain`);
        const args = adapt(argumentsFrom(primitive.params, context));
        if (accepted(primitive)(args) && suits(args)) drawn.push(args);
    }
    return drawn;
}

/** The primitive's own hand-built boundary operands, then draws from the pool, rings and spans of 0 to 4. */
function boundaryArguments(primitive) {
    const generator = makeGenerator(seedOf(`${primitive.name}/boundary`));
    const context = contextOf(() => generator.pick(BOUNDARY_POOL), cycleLengths(), cycleLengths());
    const hand = primitive.boundary?.() ?? [];
    return [...hand, ...drawArguments(primitive, BOUNDARY_COUNT, context)].slice(0, BOUNDARY_COUNT);
}

const isVector = value => typeof value?.x === 'number' && typeof value?.y === 'number';

/**
 * Full-fraction operands, a vector often being a multiple of the one before it, so that sums of products cancel; and
 * each is one for which a fused evaluation of a site that the primitive names differs from the unfused (decision 31).
 */
function fusionArguments(primitive) {
    const generator = makeGenerator(seedOf(`${primitive.name}/fusion`));
    const operand = primitive.fusionOperand?.(generator) ?? generator.fusion;
    const context = contextOf(operand, () => 3 + generator.below(4), () => 2 + generator.below(4));
    const nearParallel = args => args.map((arg, i) => {
        if (i === 0 || !isVector(arg) || !isVector(args[i - 1]) || !generator.chance(0.5)) return arg;
        const factor = generator.fusion();
        return {x: args[i - 1].x * factor, y: args[i - 1].y * factor};
    });
    const differs = args => primitive.fusion(args).some(fusionDiffers);
    return drawArguments(primitive, FUSION_COUNT, context, nearParallel, differs);
}

/** Half in unit space and half across all binades (decision 31). */
function randomArguments(primitive) {
    const generator = makeGenerator(seedOf(`${primitive.name}/random`));
    const half = RANDOM_COUNT / 2;
    const draws = [generator.unit, generator.anyBinade];
    return draws.flatMap(draw => drawArguments(primitive, half,
        contextOf(draw, () => 3 + generator.below(6), () => generator.below(9))));
}

/** The groups that a primitive draws from the generator (decision 31), in the order of its table. */
export const genericArgumentGroups = primitive => [
    ['hostile', hostileArguments(primitive)],
    ['boundary', boundaryArguments(primitive)],
    ...(primitive.fusion === undefined ? [] : [['fusion', fusionArguments(primitive)]]),
    ['random', randomArguments(primitive)],
];
