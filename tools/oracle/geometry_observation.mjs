// What upstream's strips do that their answers do not show (geometry proof decisions 5 and 6): how often the fallback
// face walk runs, and the arguments that upstream passes `Math.atan2`. Each is seen in a copy of core compiled anew,
// which holds no state that another run left, and nothing of upstream's conditions is restated.
import {withPreciseCoverage} from './coverage_session.mjs';
import {doubleHex} from './double_bits.mjs';
import {isSolverInstanceOf, straightSkeleton} from './upstream_modules.mjs';

const STRIPS_MODULE = straightSkeleton('strip-decomposition');
const FACE_WALK = 'traceFace';
const FALLBACK_WALK = 'traceFaceByGeometry';

/** A direction's two doubles by their bits, `y` first as `atan2` takes them. */
export const directionKey = ({x, y}) => `${doubleHex(y)} ${doubleHex(x)}`;

/** A `Math` that gives back the runtime's `atan2` and keeps each distinct pair of its arguments, in order seen. */
export function recordingMath() {
    const seen = new Map();
    const math = Object.create(Math);
    math.atan2 = (y, x) => {
        seen.set(directionKey({x, y}), {x, y});
        return Math.atan2(y, x);
    };
    return {math, directions: () => [...seen.values()]};
}

/** How often the function called `name` ran, by the coverage of the one instance of the strips module. */
function callsOf(scripts, name) {
    if (scripts.length !== 1) throw new Error(`the observation saw ${scripts.length} instances of the strips module`);
    return scripts[0].functions.filter(held => held.functionName === name)
        .reduce((total, {ranges}) => total + ranges[0].count, 0);
}

/**
 * `ask` of a copy of core compiled while precise coverage is open, as `{answer, fallbackWalks}`: how many times
 * upstream walked a face by geometry. It fails where the copy was never seen to walk a face, which a coverage that
 * missed the module would also give.
 */
export function observeFallbackWalks(upstream, ask) {
    const isStrips = url => isSolverInstanceOf(url, STRIPS_MODULE);
    // Call counts alone: blocks are not asked for.
    return withPreciseCoverage(isStrips, take => {
        const answer = ask(upstream.freshSolver().core);
        const scripts = take();
        if (callsOf(scripts, FACE_WALK) === 0) throw new Error('the observation saw no face walked');
        return {answer, fallbackWalks: callsOf(scripts, FALLBACK_WALK)};
    }, false);
}
