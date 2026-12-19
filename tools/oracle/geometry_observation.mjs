// What upstream's strips do that their answers do not show (geometry proof decisions 5 and 6): how often the fallback
// face walk runs, and the arguments that upstream passes `Math.atan2`. Each is seen in a copy of core compiled anew,
// which holds no state that another run left, and nothing of upstream's conditions is restated.
import {Session} from 'node:inspector';
import {doubleHex} from './double_bits.mjs';

const STRIPS_SCRIPT = 'packages/core/src/straight-skeleton/strip-decomposition.ts';
const FACE_WALK = 'traceFace';
const FALLBACK_WALK = 'traceFaceByGeometry';

/** A `Math` that gives back the runtime's `atan2` and keeps each distinct pair of its arguments, in order seen. */
export function recordingMath() {
    const seen = new Map();
    const math = Object.create(Math);
    math.atan2 = (y, x) => {
        seen.set(`${doubleHex(y)} ${doubleHex(x)}`, {x, y});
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
    const session = new Session();
    session.connect();
    // A session of this process answers each call before `post` returns.
    const post = (method, params) => {
        let answer;
        session.post(method, params, (error, result) => {
            if (error) throw error;
            answer = result;
        });
        return answer;
    };
    post('Profiler.enable');
    post('Profiler.startPreciseCoverage', {callCount: true, detailed: false});
    try {
        const answer = ask(upstream.freshCore(Math));
        const scripts = post('Profiler.takePreciseCoverage').result
            .filter(({url}) => url.startsWith(`${STRIPS_SCRIPT}?instance=`));
        if (callsOf(scripts, FACE_WALK) === 0) throw new Error('the observation saw no face walked');
        return {answer, fallbackWalks: callsOf(scripts, FALLBACK_WALK)};
    } finally {
        post('Profiler.stopPreciseCoverage');
        post('Profiler.disable');
        session.disconnect();
    }
}
