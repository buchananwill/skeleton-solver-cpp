// The words of the geometry data's grammar that its writer, its reader, its queries and its recording all name
// (geometry proof section 1's format): the policies of a strips query and the kinds of refusal.

/**
 * Each policy of a strips query, by the name its record holds: the words that spell it, and what follows them where it
 * takes an argument, `whole` being a count and `number` a double. The three corner policies answer each corner the
 * same way, whatever its context.
 */
export const STRIP_POLICIES = {
    plain: {words: ['plain']},
    merge_group: {words: ['merge_group'], argument: 'whole'},
    min_edge_length: {words: ['min_edge_length'], argument: 'number'},
    mitre: {words: ['mitre'], argument: 'number'},
    corner_previous: {words: ['corner', 'previous'], answer: 'previous'},
    corner_next: {words: ['corner', 'next'], answer: 'next'},
    corner_none: {words: ['corner', 'none'], answer: 'none'},
};

/** The refusal kinds that upstream's throws give (geometry 8): `geometry_error_kind` less the two that are not its. */
export const REFUSAL_KINDS = [
    'incomplete_result', 'invalid_offset', 'invalid_min_edge_length', 'invalid_mitre_tolerance', 'untraceable_face',
];

/** Why a projection's chain did not close (`unclosed_chain_reason`), as upstream spells it and as the data does. */
export const CHAIN_REASONS = {'no-successor': 'no_successor', 'rejoined-mid-chain': 'rejoined_mid_chain'};

/** How a query is written: its answer in full, or the digest of what the full answer would be. */
export const FORMS = ['values', 'digest'];
