// The directions whose angle upstream's strips take over the rosters' queries (geometry proof decision 5, the group
// `sites` of `direction_angle`): each distinct pair of arguments that core passes `Math.atan2`, in the order it first
// does, as a copy of core compiled anew gives them to a `Math` that records them.
import {rosterGeometryCases} from './geometry_corpus.mjs';
import {recordingMath} from './geometry_observation.mjs';
import {recordGeometryCase} from './geometry_record.mjs';

export function directionSites(upstream) {
    const {math, directions} = recordingMath();
    const core = upstream.freshCore(math);
    for (const geometryCase of rosterGeometryCases(upstream)) recordGeometryCase(core, geometryCase);
    return directions();
}
