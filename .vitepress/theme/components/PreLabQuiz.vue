<script setup lang="ts">
// A pre-lab self-check: a few questions at the end of Background that students answer before the
// lab, with instant feedback. Nothing is sent anywhere; answers are kept in this browser
// (localStorage) so a reload doesn't lose them, and "Reset" starts the quiz over.
//
// Write it as a numbered markdown list. Each question's options are a bullet list; mark the
// right one with [x]. A blockquote under the question is the explanation, shown once the student
// gets it right or gives up. For a number instead of options, write one bullet "= value", with
// an optional tolerance "= 62.5 +- 0.5" (also ±) and unit after it in backticks if you like.
//
//   <PreLabQuiz id="prelab">
//
//   1. Which register sets a pin as an output?
//      - `GPIO_DATA`
//      - [x] `GPIO_DIR`
//      - `GPIO_DEN`
//
//      > `DIR` bit = 1 makes the pin an output. `DEN` only enables it as a digital pin.
//
//   2. A 16 MHz clock with a prescaler of 64: how many µs per timer tick?
//      - = 4
//
//   </PreLabQuiz>
import { ref, computed, onMounted } from "vue";

type Choice = { html: string; correct: boolean };
type Question = {
  html: string; // the question text
  explain: string; // the blockquote, or ""
  choices: Choice[]; // empty for a numeric question
  value?: number; // numeric answer
  tol?: number;
};
type State = {
  tried: number[]; // wrong choices picked, in order
  solved: boolean;
  firstTry: boolean;
  revealed: boolean; // gave up and looked
  typed: string; // numeric attempt
  wrongTyped: boolean;
};

const props = defineProps<{ id: string; title?: string }>();
const source = ref<HTMLElement>();
const questions = ref<Question[]>([]);
const states = ref<State[]>([]);

const key = () => `prelab:${location.pathname}:${props.id}`;
const fresh = (): State => ({ tried: [], solved: false, firstTry: false, revealed: false, typed: "", wrongTyped: false });

const answered = computed(() => states.value.filter((s) => s.solved || s.revealed).length);
const firstTry = computed(() => states.value.filter((s) => s.firstTry).length);
const finished = computed(() => questions.value.length > 0 && answered.value === questions.value.length);

function save() {
  try {
    localStorage.setItem(key(), JSON.stringify(states.value));
  } catch {}
}

function pick(qi: number, ci: number) {
  const q = questions.value[qi];
  const s = states.value[qi];
  if (s.solved || s.revealed || s.tried.includes(ci)) return;
  if (q.choices[ci].correct) {
    s.solved = true;
    s.firstTry = s.tried.length === 0;
  } else {
    s.tried.push(ci);
  }
  save();
}

function parseNumber(text: string) {
  return Number(text.replace(/,/g, "").replace(/\s+/g, ""));
}

function check(qi: number) {
  const q = questions.value[qi];
  const s = states.value[qi];
  if (s.solved || s.revealed || s.typed.trim() === "") return;
  const n = parseNumber(s.typed);
  const tol = q.tol ?? Math.abs(q.value!) * 1e-3;
  if (Number.isFinite(n) && Math.abs(n - q.value!) <= tol) {
    s.solved = true;
    s.firstTry = !s.wrongTyped;
  } else {
    s.wrongTyped = true;
  }
  save();
}

function reveal(qi: number) {
  states.value[qi].revealed = true;
  save();
}

function reset() {
  states.value = questions.value.map(fresh);
  try {
    localStorage.removeItem(key());
  } catch {}
}

function choiceClass(qi: number, ci: number) {
  const q = questions.value[qi];
  const s = states.value[qi];
  if (s.tried.includes(ci)) return "wrong";
  if ((s.solved || s.revealed) && q.choices[ci].correct) return "right";
  return "";
}

// Read the questions out of the markdown that VitePress rendered into the hidden slot.
function parse(root: HTMLElement): Question[] {
  const list = root.querySelector(":scope > ol");
  if (!list) return [];
  return Array.from(list.children).map((li) => {
    const item = li.cloneNode(true) as HTMLElement;
    const quote = item.querySelector(":scope > blockquote");
    const ul = item.querySelector(":scope > ul");
    quote?.remove();
    ul?.remove();
    const q: Question = { html: item.innerHTML.trim(), explain: quote?.innerHTML.trim() ?? "", choices: [] };
    const opts = ul ? Array.from(ul.children) : [];
    const first = opts[0]?.textContent?.trim() ?? "";
    const num = opts.length === 1 && first.match(/^=\s*(-?[\d.,eE+-]+?)\s*(?:(?:\+-|±)\s*([\d.,eE]+))?(?:\s|$)/);
    if (num) {
      q.value = parseNumber(num[1]);
      if (num[2]) q.tol = parseNumber(num[2]);
    } else {
      q.choices = opts.map((o) => {
        // The site's task-list plugin renders "- [x] text" as a ticked checkbox and a label;
        // without the plugin it stays as literal "[x] text".
        const box = o.querySelector<HTMLInputElement>("input[type=checkbox]");
        if (box) {
          const label = o.querySelector("label");
          return { html: (label ? label.innerHTML : o.textContent || "").trim(), correct: box.checked };
        }
        const html = o.innerHTML.trim();
        return { html: html.replace(/^\[[x ]\]\s*/i, ""), correct: /^\[x\]/i.test(html) };
      });
    }
    return q;
  });
}

onMounted(() => {
  questions.value = parse(source.value!);
  let saved: State[] = [];
  try {
    saved = JSON.parse(localStorage.getItem(key()) || "[]");
  } catch {}
  states.value = questions.value.map((_, i) => ({ ...fresh(), ...(saved[i] || {}) }));
});
</script>

<template>
  <section class="prelab" :class="{ complete: finished }" :aria-label="title || 'Pre-lab check'">
    <div class="prelab-head">
      <span class="prelab-title">{{ title || "Pre-lab check" }}</span>
      <span class="prelab-count" v-if="questions.length">
        <template v-if="finished">{{ firstTry }} of {{ questions.length }} right first try</template>
        <template v-else>{{ answered }} / {{ questions.length }}</template>
      </span>
      <button v-if="answered" type="button" class="prelab-reset" @click="reset">Reset</button>
    </div>

    <ol class="prelab-list">
      <li v-for="(q, qi) in questions" :key="qi" class="prelab-q">
        <div class="prelab-text" v-html="q.html" />

        <div v-if="q.choices.length" class="prelab-choices" role="group">
          <button
            v-for="(c, ci) in q.choices"
            :key="ci"
            type="button"
            class="prelab-choice"
            :class="choiceClass(qi, ci)"
            :disabled="states[qi].solved || states[qi].revealed"
            @click="pick(qi, ci)"
          >
            <span class="prelab-mark" aria-hidden="true">
              <svg v-if="choiceClass(qi, ci) === 'right'" viewBox="0 0 16 16" width="14" height="14"><path d="M3 8.5l3.2 3L13 4.5" fill="none" stroke="currentColor" stroke-width="2" stroke-linecap="round" stroke-linejoin="round"/></svg>
              <svg v-else-if="choiceClass(qi, ci) === 'wrong'" viewBox="0 0 16 16" width="14" height="14"><path d="M4 4l8 8M12 4l-8 8" fill="none" stroke="currentColor" stroke-width="2" stroke-linecap="round"/></svg>
            </span>
            <span v-html="c.html" />
            <span class="sr-only" v-if="choiceClass(qi, ci)">{{ choiceClass(qi, ci) === "right" ? "(correct)" : "(wrong)" }}</span>
          </button>
        </div>

        <form v-else class="prelab-number" @submit.prevent="check(qi)">
          <input
            v-model="states[qi].typed"
            type="text"
            inputmode="decimal"
            autocomplete="off"
            :aria-label="`Answer to question ${qi + 1}`"
            :class="{ right: states[qi].solved, wrong: states[qi].wrongTyped && !states[qi].solved }"
            :disabled="states[qi].solved || states[qi].revealed"
            @input="states[qi].wrongTyped = false"
          />
          <button type="submit" class="prelab-btn" :disabled="states[qi].solved || states[qi].revealed">Check</button>
          <span v-if="states[qi].revealed && !states[qi].solved" class="prelab-answer">
            Answer: {{ q.value }}<template v-if="q.tol"> (± {{ q.tol }})</template>
          </span>
        </form>

        <p class="prelab-feedback" aria-live="polite">
          <template v-if="states[qi].solved">Correct.</template>
          <template v-else-if="states[qi].revealed">Answer shown. Read the explanation, then try the next one.</template>
          <template v-else-if="states[qi].tried.length || states[qi].wrongTyped">
            Not quite, try again or
            <button type="button" class="prelab-link" @click="reveal(qi)">show the answer</button>.
          </template>
        </p>

        <div v-if="q.explain && (states[qi].solved || states[qi].revealed)" class="prelab-explain" v-html="q.explain" />
      </li>
    </ol>

    <div ref="source" class="prelab-source" hidden><slot /></div>
  </section>
</template>

<style>
.prelab {
  margin: 24px 0;
  border: 1px solid var(--vp-c-divider);
  border-left: 4px solid var(--vp-c-brand-1);
  border-radius: 8px;
  background: var(--vp-c-bg-soft);
}
.prelab.complete {
  border-left-color: var(--vp-c-green-1);
}
.prelab-head {
  display: flex;
  align-items: center;
  gap: 12px;
  padding: 10px 16px;
  border-bottom: 1px solid var(--vp-c-divider);
}
.prelab-title {
  font-weight: 600;
}
.prelab-count {
  color: var(--vp-c-text-2);
  font-size: 14px;
  font-variant-numeric: tabular-nums;
}
.prelab-reset {
  margin-left: auto;
  padding: 2px 12px;
  border: 1px solid var(--vp-c-divider);
  border-radius: 6px;
  font-size: 13px;
  color: var(--vp-c-text-2);
  background: var(--vp-c-bg);
}
.prelab-reset:hover {
  color: var(--vp-c-text-1);
  border-color: var(--vp-c-brand-1);
}
.vp-doc ol.prelab-list {
  margin: 0;
  padding: 4px 16px 4px 40px;
}
.vp-doc .prelab-q {
  margin: 0;
  padding: 14px 0;
}
.vp-doc .prelab-q + .prelab-q {
  border-top: 1px solid var(--vp-c-divider);
}
.vp-doc .prelab-text > p {
  margin: 0 0 10px;
}
.prelab-choices {
  display: flex;
  flex-direction: column;
  gap: 6px;
}
.prelab-choice {
  display: flex;
  align-items: baseline;
  gap: 10px;
  width: 100%;
  padding: 8px 12px;
  border: 1px solid var(--vp-c-divider);
  border-radius: 6px;
  background: var(--vp-c-bg);
  color: var(--vp-c-text-1);
  font-size: 15px;
  line-height: 1.5;
  text-align: left;
  cursor: pointer;
}
.prelab-choice:not(:disabled):not(.wrong):hover {
  border-color: var(--vp-c-brand-1);
}
.prelab-choice:disabled {
  cursor: default;
}
.prelab-choice.wrong {
  border-color: var(--vp-c-red-1);
  color: var(--vp-c-text-2);
  cursor: default;
}
.prelab-choice.right {
  border-color: var(--vp-c-green-1);
  background: var(--vp-c-green-soft);
}
.prelab-mark {
  flex: none;
  width: 14px;
  align-self: center;
  display: flex;
}
.prelab-choice.wrong .prelab-mark {
  color: var(--vp-c-red-1);
}
.prelab-choice.right .prelab-mark {
  color: var(--vp-c-green-1);
}
.prelab-number {
  display: flex;
  flex-wrap: wrap;
  align-items: center;
  gap: 8px;
}
.prelab-number input {
  width: 9em;
  padding: 6px 10px;
  border: 1px solid var(--vp-c-divider);
  border-radius: 6px;
  background: var(--vp-c-bg);
  font-variant-numeric: tabular-nums;
}
.prelab-number input:focus {
  outline: none;
  border-color: var(--vp-c-brand-1);
}
.prelab-number input.right {
  border-color: var(--vp-c-green-1);
  background: var(--vp-c-green-soft);
}
.prelab-number input.wrong {
  border-color: var(--vp-c-red-1);
}
.prelab-btn {
  padding: 6px 14px;
  border: 1px solid var(--vp-c-brand-1);
  border-radius: 6px;
  color: var(--vp-c-brand-1);
  font-size: 14px;
  font-weight: 500;
}
.prelab-btn:not(:disabled):hover {
  background: var(--vp-c-brand-soft);
}
.prelab-btn:disabled {
  border-color: var(--vp-c-divider);
  color: var(--vp-c-text-3);
}
.prelab-answer {
  color: var(--vp-c-text-2);
  font-size: 14px;
}
.vp-doc .prelab-feedback {
  min-height: 0;
  margin: 8px 0 0;
  font-size: 14px;
  color: var(--vp-c-text-2);
}
.vp-doc .prelab-feedback:empty {
  display: none;
}
.prelab-link {
  color: var(--vp-c-brand-1);
  text-decoration: underline;
  text-underline-offset: 2px;
  font-size: inherit;
}
.vp-doc .prelab-explain {
  margin-top: 10px;
  padding: 8px 12px;
  border-radius: 6px;
  background: var(--vp-c-bg);
  font-size: 14px;
  color: var(--vp-c-text-2);
}
.vp-doc .prelab-explain > p {
  margin: 0;
}
.vp-doc .prelab-explain > p + p {
  margin-top: 8px;
}
.prelab .sr-only {
  position: absolute;
  width: 1px;
  height: 1px;
  overflow: hidden;
  clip: rect(0 0 0 0);
}
</style>
