// One session of V8's precise coverage over this process (numeric decision 30, single-loop proof decision 5,
// geometry proof decision 6): the coverage of the scripts that `isWanted` names, which each `take` reports and
// resets.
import {Session} from 'node:inspector';

/**
 * Runs `run(take)` with coverage on. `take()` answers the coverage of the wanted scripts since the last `take`, and
 * V8 reports the blocks of a function only if it was compiled after the session began. `detailed` asks for blocks;
 * without it each function answers with its call count.
 */
export function withPreciseCoverage(isWanted, run, detailed = true) {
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
    const take = () => post('Profiler.takePreciseCoverage').result.filter(script => isWanted(script.url));
    post('Profiler.enable');
    post('Profiler.startPreciseCoverage', {callCount: true, detailed});
    try {
        return run(take);
    } finally {
        post('Profiler.stopPreciseCoverage');
        post('Profiler.disable');
        session.disconnect();
    }
}
