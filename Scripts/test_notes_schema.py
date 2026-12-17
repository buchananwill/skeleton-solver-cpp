#!/usr/bin/env python3
"""Tests for notes_schema.py.

Each error-class test builds a tiny fixture corpus in a temp directory and asserts that
check's underlying run_check() reports the expected rule. Per the migration spec's tooling
contract (Notes/meta/notes-schema-work-lifecycle-decisions.md SS2, decision 9), every such test
was convicted by mutation during development: the corresponding rule was temporarily disabled in
notes_schema.py, the test suite was re-run to confirm that specific test failed, and the rule was
then restored. See the implementing session's report for the list of rules convicted this way.
"""

import tempfile
import unittest
from pathlib import Path

import yaml

import notes_schema
from notes_schema import (
    build_requires_graph,
    components_index,
    design_frontier,
    downstream_counts,
    longest_open_chain,
    load_corpus,
    run_check,
    build_frontier,
)


def fm_text(data: dict, body: str = "# Body\n") -> str:
    """Render a front matter dict plus a body into full markdown text."""
    return "---\n" + yaml.safe_dump(data, sort_keys=False) + "---\n\n" + body


def base_fields(**overrides) -> dict:
    data = {
        "title": "Sample Title",
        "type": "decision-spec",
        "area": "meta",
        "status": "proposed",
        "date": "2026-01-01",
    }
    data.update(overrides)
    return data


class NotesFixtureCase(unittest.TestCase):
    """Base class providing a scratch Notes/ (and optional Source/) corpus per test."""

    def setUp(self):
        self._tmp = tempfile.TemporaryDirectory()
        self.addCleanup(self._tmp.cleanup)
        self.tmp_path = Path(self._tmp.name)
        self.notes_root = self.tmp_path / "Notes"
        self.notes_root.mkdir()
        self.source_root = self.tmp_path / "Source"
        self.source_root.mkdir()

    def write(self, rel_path: str, content: str) -> Path:
        p = self.notes_root / rel_path
        p.parent.mkdir(parents=True, exist_ok=True)
        p.write_text(content, encoding="utf-8")
        return p

    def write_source(self, rel_path: str, content: str) -> Path:
        p = self.source_root / rel_path
        p.parent.mkdir(parents=True, exist_ok=True)
        p.write_text(content, encoding="utf-8")
        return p

    def check(self):
        return run_check(self.notes_root, self.source_root)

    def assertRule(self, findings, rule, severity="error", section=None):
        matches = [f for f in findings if f.rule == rule and f.severity == severity]
        if section is not None:
            matches = [f for f in matches if f.section == section]
        self.assertTrue(
            matches,
            f"expected a {severity} with rule '{rule}'"
            + (f" in section '{section}'" if section else "")
            + f", got: {[(f.section, f.rule, f.severity, f.message) for f in findings]}",
        )

    def assertNoRule(self, findings, rule):
        matches = [f for f in findings if f.rule == rule]
        self.assertFalse(matches, f"did not expect rule '{rule}', got: {matches}")


# ---------------------------------------------------------------------------
# Front Matter
# ---------------------------------------------------------------------------


class TestFrontMatterRules(NotesFixtureCase):
    def test_unknown_key(self):
        self.write("doc.md", fm_text(base_fields(nonsense_key="oops")))
        self.assertRule(self.check(), "unknown-key", section="Front Matter")

    def test_missing_key(self):
        data = base_fields()
        del data["date"]
        self.write("doc.md", fm_text(data))
        self.assertRule(self.check(), "missing-key", section="Front Matter")

    def test_bad_area(self):
        self.write("doc.md", fm_text(base_fields(area="not-a-real-area")))
        self.assertRule(self.check(), "bad-area", section="Front Matter")

    def test_bad_priority(self):
        self.write("doc.md", fm_text(base_fields(priority="urgent")))
        self.assertRule(self.check(), "bad-priority", section="Front Matter")

    def test_path_does_not_resolve(self):
        self.write(
            "doc.md",
            fm_text(base_fields(type="decision-spec", status="proposed", part_of=["nowhere.md"])),
        )
        self.assertRule(self.check(), "path-does-not-resolve", section="Front Matter")

    def test_bad_value_type(self):
        # part_of must be a list; give it a bare scalar instead.
        self.write(
            "doc.md",
            fm_text(base_fields(type="decision-spec", status="proposed", part_of="not-a-list.md")),
        )
        self.assertRule(self.check(), "bad-value-type", section="Front Matter")

    def test_parse_error(self):
        self.write("doc.md", "---\ntitle: [unclosed flow sequence\nstatus: proposed\n---\n\nBody\n")
        self.assertRule(self.check(), "parse-error", section="Front Matter")

    def test_missing_frontmatter(self):
        self.write("doc.md", "# Just a heading\n\nNo front matter at all.\n")
        self.assertRule(self.check(), "missing-frontmatter", section="Front Matter")


# ---------------------------------------------------------------------------
# Types
# ---------------------------------------------------------------------------


class TestTypeRules(NotesFixtureCase):
    def test_bad_type(self):
        self.write("doc.md", fm_text(base_fields(type="not-a-type")))
        self.assertRule(self.check(), "bad-type", section="Types")

    def test_bad_status(self):
        self.write("doc.md", fm_text(base_fields(type="design-vision", status="draft")))
        self.assertRule(self.check(), "bad-status", section="Types")

    def test_underscore_not_active(self):
        self.write(
            "_index.md",
            fm_text(base_fields(type="design-vision", status="speculative")),
        )
        self.assertRule(self.check(), "underscore-not-active", section="Types")

    def test_superseded_missing_target(self):
        self.write(
            "vision.md",
            fm_text(base_fields(type="design-vision", status="superseded")),
        )
        self.assertRule(self.check(), "superseded-missing-target", section="Types")

    def test_speculative_part_of_non_speculative(self):
        self.write(
            "active-vision.md",
            fm_text(base_fields(type="design-vision", status="active")),
        )
        self.write(
            "spec-vision.md",
            fm_text(
                base_fields(
                    type="design-vision", status="speculative", part_of=["active-vision.md"]
                )
            ),
        )
        self.assertRule(self.check(), "speculative-part-of-non-speculative", section="Types")

    def test_roadmap_not_part_of_active_vision(self):
        self.write(
            "vision.md",
            fm_text(base_fields(type="design-vision", status="speculative")),
        )
        self.write(
            "roadmap.md",
            fm_text(
                base_fields(type="roadmap", status="proposed", part_of=["vision.md"])
            ),
        )
        self.assertRule(self.check(), "roadmap-not-part-of-active-vision", section="Types")

    def test_roadmap_may_stand_alone(self):
        self.write("roadmap.md", fm_text(base_fields(type="roadmap", status="proposed")))
        rules = [finding.rule for finding in self.check()]
        self.assertNotIn("roadmap-not-part-of-active-vision", rules)


# ---------------------------------------------------------------------------
# Edges
# ---------------------------------------------------------------------------


class TestEdgeRules(NotesFixtureCase):
    def test_superseded_by_misplaced(self):
        self.write(
            "vision-b.md",
            fm_text(base_fields(type="design-vision", status="active")),
        )
        self.write(
            "vision-a.md",
            fm_text(
                base_fields(type="design-vision", status="active", superseded_by="vision-b.md")
            ),
        )
        self.assertRule(self.check(), "superseded-by-misplaced", section="Edges")

    def test_bad_declarer(self):
        self.write(
            "roadmap.md",
            fm_text(base_fields(type="roadmap", status="proposed")),
        )
        # depends_on may only be declared by roadmap, decision-spec, issue -- not design-vision.
        self.write(
            "vision.md",
            fm_text(
                base_fields(type="design-vision", status="active", depends_on=["roadmap.md"])
            ),
        )
        self.assertRule(self.check(), "bad-declarer", section="Edges")

    def test_bad_target_type(self):
        self.write(
            "journal.md",
            fm_text(base_fields(type="workflow", status="active")),
        )
        # part_of may not name a workflow document.
        self.write(
            "roadmap.md",
            fm_text(
                base_fields(type="roadmap", status="proposed", part_of=["journal.md"])
            ),
        )
        self.assertRule(self.check(), "bad-target-type", section="Edges")

    def test_targets_superseded_vision(self):
        self.write(
            "vision-b.md",
            fm_text(base_fields(type="design-vision", status="active")),
        )
        self.write(
            "vision-a.md",
            fm_text(
                base_fields(type="design-vision", status="superseded", superseded_by="vision-b.md")
            ),
        )
        self.write(
            "roadmap.md",
            fm_text(
                base_fields(type="roadmap", status="proposed", part_of=["vision-a.md"])
            ),
        )
        self.assertRule(self.check(), "targets-superseded-vision", section="Edges")

    def test_cycle(self):
        # A part_of B and A depends_on B -> B requires A (part_of) and A requires B (depends_on).
        self.write(
            "vision.md",
            fm_text(base_fields(type="design-vision", status="active")),
        )
        self.write(
            "spec-b.md",
            fm_text(
                base_fields(
                    title="Spec B",
                    type="decision-spec",
                    status="proposed",
                    part_of=["vision.md"],
                )
            ),
        )
        self.write(
            "spec-a.md",
            fm_text(
                base_fields(
                    title="Spec A",
                    type="decision-spec",
                    status="proposed",
                    part_of=["spec-b.md"],
                    depends_on=["spec-b.md"],
                )
            ),
        )
        self.assertRule(self.check(), "cycle", section="Edges")


# ---------------------------------------------------------------------------
# Superseded roadmaps
# ---------------------------------------------------------------------------


class SupersededRoadmapCase(NotesFixtureCase):
    """Fixture helpers for a roadmap superseded by a vision."""

    def write_visions(self):
        self.write("vision-old.md", fm_text(base_fields(title="Old", type="design-vision", status="active")))
        self.write("vision-new.md", fm_text(base_fields(title="New", type="design-vision", status="active")))

    def write_superseded_roadmap(self, **overrides):
        fields = dict(
            title="Retired Roadmap",
            type="roadmap",
            status="superseded",
            part_of=["vision-old.md"],
            superseded_by="vision-new.md",
        )
        fields.update(overrides)
        fields = {key: value for key, value in fields.items() if value is not None}
        return self.write("roadmap.md", fm_text(base_fields(**fields)))

    def errors(self):
        return [f for f in self.check() if f.severity == "error"]


class TestSupersededRoadmapStatus(SupersededRoadmapCase):
    def test_superseded_roadmap_is_accepted(self):
        self.write_visions()
        self.write_superseded_roadmap()
        errors = self.errors()
        self.assertEqual(errors, [], f"expected no errors, got: {[e.format() for e in errors]}")

    def test_superseded_roadmap_requires_superseded_by(self):
        self.write_visions()
        fields = base_fields(title="Retired Roadmap", type="roadmap", status="superseded", part_of=["vision-old.md"])
        self.write("roadmap.md", fm_text(fields))
        self.assertRule(self.check(), "superseded-missing-target", section="Types")

    def test_superseded_by_on_unsuperseded_roadmap_is_misplaced(self):
        self.write_visions()
        self.write_superseded_roadmap(status="approved")
        self.assertRule(self.check(), "superseded-by-misplaced", section="Edges")

    def test_superseded_by_on_decision_spec_is_misplaced(self):
        self.write_visions()
        self.write("spec.md", fm_text(base_fields(type="decision-spec", status="proposed", superseded_by="vision-new.md")))
        self.assertRule(self.check(), "superseded-by-misplaced", section="Edges")

    def test_superseded_by_must_name_a_vision(self):
        self.write_visions()
        self.write("other-roadmap.md", fm_text(base_fields(title="Other", type="roadmap", status="proposed", part_of=["vision-old.md"])))
        self.write_superseded_roadmap(superseded_by="other-roadmap.md")
        self.assertRule(self.check(), "bad-target-type", section="Edges")

    def test_superseded_by_may_not_name_a_superseded_vision(self):
        self.write_visions()
        self.write(
            "vision-dead.md",
            fm_text(base_fields(title="Dead", type="design-vision", status="superseded", superseded_by="vision-new.md")),
        )
        self.write_superseded_roadmap(superseded_by="vision-dead.md")
        self.assertRule(self.check(), "targets-superseded-vision", section="Edges")

    def test_superseded_stays_invalid_for_decision_spec(self):
        self.write_visions()
        self.write("spec.md", fm_text(base_fields(type="decision-spec", status="superseded")))
        self.assertRule(self.check(), "bad-status", section="Types")


class TestSupersededRoadmapEdges(SupersededRoadmapCase):
    def test_part_of_may_not_name_superseded_roadmap(self):
        self.write_visions()
        self.write_superseded_roadmap()
        self.write("spec.md", fm_text(base_fields(type="decision-spec", status="proposed", part_of=["roadmap.md"])))
        self.assertRule(self.check(), "targets-superseded-roadmap", section="Edges")

    def test_depends_on_may_not_name_superseded_roadmap(self):
        self.write_visions()
        self.write_superseded_roadmap()
        self.write("spec.md", fm_text(base_fields(type="decision-spec", status="proposed", depends_on=["roadmap.md"])))
        self.assertRule(self.check(), "targets-superseded-roadmap", section="Edges")

    def test_active_journal_may_not_record_superseded_roadmap(self):
        self.write_visions()
        self.write_superseded_roadmap()
        self.write("journal.md", fm_text(base_fields(type="workflow", status="active", record_of=["roadmap.md"])))
        self.assertRule(self.check(), "targets-superseded-roadmap", section="Edges")

    def test_archived_journal_may_keep_record_of_superseded_roadmap(self):
        self.write_visions()
        self.write_superseded_roadmap()
        self.write("journal.md", fm_text(base_fields(type="workflow", status="archived", record_of=["roadmap.md"])))
        findings = self.check()
        self.assertNoRule(findings, "targets-superseded-roadmap")
        errors = [f for f in findings if f.severity == "error"]
        self.assertEqual(errors, [], f"expected no errors, got: {[e.format() for e in errors]}")

    def test_archived_journal_still_may_not_record_superseded_vision(self):
        self.write("vision-new.md", fm_text(base_fields(title="New", type="design-vision", status="active")))
        self.write(
            "vision-dead.md",
            fm_text(base_fields(title="Dead", type="design-vision", status="superseded", superseded_by="vision-new.md")),
        )
        self.write("journal.md", fm_text(base_fields(type="workflow", status="archived", record_of=["vision-dead.md"])))
        self.assertRule(self.check(), "targets-superseded-vision", section="Edges")

    def test_superseded_roadmap_may_not_be_part_of_superseded_vision(self):
        self.write_visions()
        self.write(
            "vision-dead.md",
            fm_text(base_fields(title="Dead", type="design-vision", status="superseded", superseded_by="vision-new.md")),
        )
        self.write_superseded_roadmap(part_of=["vision-old.md", "vision-dead.md"])
        self.assertRule(self.check(), "targets-superseded-vision", section="Edges")


class TestSupersededRoadmapReports(SupersededRoadmapCase):
    def load(self):
        docs, _ = load_corpus(self.notes_root)
        requires = build_requires_graph(docs, self.notes_root)
        comps = components_index(docs, self.notes_root)
        return docs, requires, comps

    def test_superseded_roadmap_is_finished_not_open(self):
        self.write_visions()
        self.write_superseded_roadmap()
        docs, _, _ = self.load()
        self.assertTrue(docs["roadmap.md"].is_finished())
        self.assertFalse(docs["roadmap.md"].is_open())

    def test_superseded_does_not_finish_other_types(self):
        self.write("spec.md", fm_text(base_fields(type="decision-spec", status="superseded")))
        docs, _, _ = self.load()
        self.assertFalse(docs["spec.md"].is_finished())

    def test_superseded_roadmap_does_not_block_build_frontier(self):
        self.write_visions()
        self.write_superseded_roadmap()
        self.write("spec.md", fm_text(base_fields(type="decision-spec", status="approved", depends_on=["roadmap.md"])))
        docs, requires, comps = self.load()
        self.assertIn("spec.md", {d.id for d in build_frontier(docs, requires, comps)})

    def test_unsuperseded_roadmap_still_blocks_build_frontier(self):
        self.write_visions()
        self.write_superseded_roadmap(status="proposed", superseded_by=None)
        self.write("spec.md", fm_text(base_fields(type="decision-spec", status="approved", depends_on=["roadmap.md"])))
        docs, requires, comps = self.load()
        self.assertNotIn("spec.md", {d.id for d in build_frontier(docs, requires, comps)})

    def test_superseded_roadmap_is_off_design_frontier(self):
        self.write_visions()
        self.write_superseded_roadmap()
        docs, requires, comps = self.load()
        frontier = design_frontier(docs, requires, comps)
        self.assertNotIn("roadmap.md", {d.id for d in frontier["proposed_iterating"]})
        self.assertNotIn("roadmap.md", {d.id for d in frontier["exhausted_anchors"]})

    def test_superseded_roadmap_is_off_critical_path_and_downstream_counts(self):
        self.write_visions()
        self.write("spec.md", fm_text(base_fields(type="decision-spec", status="approved")))
        self.write_superseded_roadmap(depends_on=["spec.md"])
        docs, requires, _ = self.load()
        # The superseded roadmap requires the open spec, yet is neither on the chain nor counted downstream of it.
        self.assertEqual(longest_open_chain(docs, requires, area=None), ["spec.md"])
        self.assertEqual(downstream_counts(docs, requires)["spec.md"], 0)

    def test_superseded_dependency_does_not_warn_implementing_spec(self):
        self.write_visions()
        self.write_superseded_roadmap()
        self.write("spec.md", fm_text(base_fields(type="decision-spec", status="implementing", depends_on=["roadmap.md"])))
        self.assertNoRule(self.check(), "implementing-with-unfinished-dependency")


# ---------------------------------------------------------------------------
# Enforcement and Reports
# ---------------------------------------------------------------------------


class TestEnforcementRules(NotesFixtureCase):
    def test_unfinished_component(self):
        self.write(
            "vision.md",
            fm_text(base_fields(type="design-vision", status="active")),
        )
        self.write(
            "roadmap.md",
            fm_text(
                base_fields(
                    title="Roadmap",
                    type="roadmap",
                    status="completed",
                    part_of=["vision.md"],
                )
            ),
        )
        self.write(
            "spec.md",
            fm_text(
                base_fields(
                    title="Spec",
                    type="decision-spec",
                    status="proposed",
                    part_of=["roadmap.md"],
                )
            ),
        )
        self.assertRule(self.check(), "unfinished-component", section="Enforcement and Reports")

    def test_issue_filename_wrong_type(self):
        self.write(
            "ISSUE-something.md",
            fm_text(base_fields(title="Not really an issue", type="workflow", status="active")),
        )
        self.assertRule(self.check(), "issue-filename-wrong-type", section="Enforcement and Reports")

    def test_issue_type_wrong_filename(self):
        self.write(
            "misnamed.md",
            fm_text(base_fields(title="An issue", type="issue", status="open")),
        )
        self.assertRule(self.check(), "issue-type-wrong-filename", section="Enforcement and Reports")

    def test_resolved_is_not_an_issue_status(self):
        # A fixed issue is deleted in the merge that fixes it; it is never marked resolved.
        self.write(
            "ISSUE-fixed.md",
            fm_text(base_fields(title="Fixed", type="issue", status="resolved", verified_by=[])),
        )
        self.assertRule(self.check(), "bad-status", section="Types")

    def test_warning_spec_too_long(self):
        body = "# Body\n\n" + ("Line of text.\n" * 501)
        self.write("long-spec.md", fm_text(base_fields(status="proposed"), body=body))
        self.assertRule(self.check(), "spec-too-long", severity="warning", section="Enforcement and Reports")

    def test_warning_unfinished_dependency(self):
        self.write(
            "dep-spec.md",
            fm_text(base_fields(title="Dependency", type="decision-spec", status="proposed")),
        )
        self.write(
            "impl-spec.md",
            fm_text(
                base_fields(
                    title="Implementing",
                    type="decision-spec",
                    status="implementing",
                    depends_on=["dep-spec.md"],
                )
            ),
        )
        self.assertRule(
            self.check(),
            "implementing-with-unfinished-dependency",
            severity="warning",
            section="Enforcement and Reports",
        )


# ---------------------------------------------------------------------------
# Evidence
# ---------------------------------------------------------------------------


class TestEvidenceRules(NotesFixtureCase):
    def test_verified_by_missing(self):
        self.write(
            "spec.md",
            fm_text(base_fields(type="decision-spec", status="completed")),
        )
        self.assertRule(self.check(), "verified-by-missing", section="Evidence")

    def test_verified_by_not_found(self):
        self.write(
            "spec.md",
            fm_text(
                base_fields(
                    type="decision-spec",
                    status="completed",
                    verified_by=["skeleton.nothing.matches"],
                )
            ),
        )
        self.write_source("SomeFile.cpp", "// nothing relevant here\n")
        self.assertRule(self.check(), "verified-by-not-found", section="Evidence")

    def test_verified_by_found_no_error(self):
        self.write(
            "spec.md",
            fm_text(
                base_fields(
                    type="decision-spec",
                    status="completed",
                    verified_by=["skeleton.meta.sample"],
                )
            ),
        )
        self.write_source("SomeFile.cpp", '"skeleton.meta.sample"\n')
        self.assertNoRule(self.check(), "verified-by-not-found")


# ---------------------------------------------------------------------------
# Clean corpus
# ---------------------------------------------------------------------------


class TestCleanCorpus(NotesFixtureCase):
    def test_clean_corpus_has_no_errors(self):
        self.write(
            "vision.md",
            fm_text(base_fields(title="A Vision", type="design-vision", status="active")),
        )
        self.write(
            "roadmap.md",
            fm_text(
                base_fields(
                    title="A Roadmap", type="roadmap", status="proposed", part_of=["vision.md"]
                )
            ),
        )
        self.write(
            "spec-open.md",
            fm_text(
                base_fields(
                    title="Open Spec",
                    type="decision-spec",
                    status="approved",
                    part_of=["roadmap.md"],
                )
            ),
        )
        self.write(
            "spec-done.md",
            fm_text(
                base_fields(
                    title="Done Spec",
                    type="decision-spec",
                    status="completed",
                    part_of=["roadmap.md"],
                    verified_by=["skeleton.meta.sample"],
                )
            ),
        )
        self.write(
            "ISSUE-open-one.md",
            fm_text(base_fields(title="An Issue", type="issue", status="open")),
        )
        self.write(
            "journal.md",
            fm_text(
                base_fields(
                    title="Arc Journal",
                    type="workflow",
                    status="active",
                    record_of=["spec-done.md"],
                )
            ),
        )
        self.write_source("SomeFile.cpp", '"skeleton.meta.sample"\n')

        findings = self.check()
        errors = [f for f in findings if f.severity == "error"]
        self.assertEqual(errors, [], f"expected a clean corpus, got: {[e.format() for e in errors]}")


# ---------------------------------------------------------------------------
# Report views
# ---------------------------------------------------------------------------


class TestReportViews(NotesFixtureCase):
    def test_build_frontier_unblocked_no_open_component(self):
        self.write(
            "vision.md",
            fm_text(base_fields(title="Vision", type="design-vision", status="active")),
        )
        self.write(
            "roadmap.md",
            fm_text(
                base_fields(
                    title="Roadmap", type="roadmap", status="proposed", part_of=["vision.md"]
                )
            ),
        )
        # Ready: approved, no dependencies, no open component.
        self.write(
            "ready-spec.md",
            fm_text(
                base_fields(
                    title="Ready Spec",
                    type="decision-spec",
                    status="approved",
                    part_of=["roadmap.md"],
                )
            ),
        )
        # Blocked: approved but depends_on an unfinished spec.
        self.write(
            "blocking-dep.md",
            fm_text(
                base_fields(title="Blocking Dependency", type="decision-spec", status="proposed")
            ),
        )
        self.write(
            "blocked-spec.md",
            fm_text(
                base_fields(
                    title="Blocked Spec",
                    type="decision-spec",
                    status="approved",
                    depends_on=["blocking-dep.md"],
                )
            ),
        )

        docs, _ = load_corpus(self.notes_root)
        requires = build_requires_graph(docs, self.notes_root)
        comps = components_index(docs, self.notes_root)
        frontier_ids = {d.id for d in build_frontier(docs, requires, comps)}

        self.assertIn("ready-spec.md", frontier_ids)
        self.assertNotIn("blocked-spec.md", frontier_ids)

    def test_design_frontier_exhausted_anchor(self):
        self.write(
            "vision.md",
            fm_text(base_fields(title="Vision", type="design-vision", status="active")),
        )
        self.write(
            "spec-done.md",
            fm_text(
                base_fields(
                    title="Done Spec",
                    type="decision-spec",
                    status="completed",
                    part_of=["vision.md"],
                    verified_by=[],
                )
            ),
        )

        docs, _ = load_corpus(self.notes_root)
        requires = build_requires_graph(docs, self.notes_root)
        comps = components_index(docs, self.notes_root)
        frontier = design_frontier(docs, requires, comps)
        anchor_ids = {d.id for d in frontier["exhausted_anchors"]}
        self.assertIn("vision.md", anchor_ids)

    def test_downstream_count_and_critical_path(self):
        # R (roadmap) requires S (spec) requires I (issue); all open.
        self.write(
            "vision.md",
            fm_text(base_fields(title="Vision", type="design-vision", status="active")),
        )
        self.write(
            "issue.md",
            fm_text(base_fields(title="Issue", type="issue", status="open")),
        )
        self.write(
            "spec.md",
            fm_text(
                base_fields(
                    title="Spec",
                    type="decision-spec",
                    status="approved",
                    depends_on=["issue.md"],
                )
            ),
        )
        self.write(
            "roadmap.md",
            fm_text(
                base_fields(
                    title="Roadmap",
                    type="roadmap",
                    status="proposed",
                    part_of=["vision.md"],
                    depends_on=["spec.md"],
                )
            ),
        )

        docs, _ = load_corpus(self.notes_root)
        requires = build_requires_graph(docs, self.notes_root)
        counts = downstream_counts(docs, requires)

        # roadmap.md and spec.md both transitively require issue.md.
        self.assertEqual(counts["issue.md"], 2)
        # roadmap.md transitively requires spec.md.
        self.assertEqual(counts["spec.md"], 1)
        self.assertEqual(counts["roadmap.md"], 0)

        chain = longest_open_chain(docs, requires, area=None)
        self.assertEqual(chain, ["roadmap.md", "spec.md", "issue.md"])


if __name__ == "__main__":
    unittest.main()
