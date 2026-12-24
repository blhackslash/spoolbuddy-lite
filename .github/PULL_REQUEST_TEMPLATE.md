## What does this PR change?

<!-- Short description of the change and why it is needed. -->

Closes #

## Checklist

- [ ] The firmware compiles and the case exports (the *Build* workflow)
- [ ] Tried on real hardware or printed, or the description says that it wasn't
- [ ] The documentation is updated where needed

## AI declaration

<!-- Tick what applies; the check derives the whole declaration from the ticks, and
     the person who opened the PR is the responsible human for whatever created the change.
     Keep the questions as they are.
     Opened by a bot or app account? Add a line "Responsible person: @login" below this comment.
     An independent AI review isn't declared here: the reviewer records it in the review folder.
     What each level means: https://www.industrial-mathematics.org/aisignoff/levels/ -->

Generation (tick exactly one: the highest level of any substantial part):
- [ ] **G0** Written by a human, without AI
- [ ] **G1** AI-assisted: a human wrote it, AI suggested or edited parts
- [ ] **G2** AI-generated: AI wrote substantial parts, a human directed the work and edited the result
- [ ] **G3** AI-autonomous: an agent produced it largely end to end

AI models that wrote parts of it (G1-G3, tick all that apply, and write the effort it ran with after "effort="):
<!-- The efforts the gate allows: Claude Sonnet 5 (Anthropic): low, medium, high, xhigh, max; Claude Opus 5 (Anthropic): low, medium, high, xhigh, max; Claude Fable 5 (Anthropic): low, medium, high, xhigh, max; GPT Terra 6 (OpenAI): low, medium, high, xhigh, max, ultra; GPT Sol 6 (OpenAI): low, medium, high, xhigh, max, ultra; GPT Astra 6 (OpenAI): low, medium, high, xhigh, max, ultra. Left empty, it counts as the default effort (Claude Sonnet 5 (Anthropic): medium; Claude Opus 5 (Anthropic): medium; Claude Fable 5 (Anthropic): medium; GPT Terra 6 (OpenAI): medium; GPT Sol 6 (OpenAI): medium; GPT Astra 6 (OpenAI): medium), or else the model's smallest tier. -->
- [ ] **Claude Sonnet 5** (Anthropic) [effort=]
- [ ] **Claude Opus 5** (Anthropic) [effort=]
- [ ] **Claude Fable 5** (Anthropic) [effort=]
- [ ] **GPT Terra 6** (OpenAI) [effort=]
- [ ] **GPT Sol 6** (OpenAI) [effort=]
- [ ] **GPT Astra 6** (OpenAI) [effort=]
- [ ] **Other:** 

Human review (at least H0 is required; the levels build on each other: tick the highest one you did):
- [ ] **H0** I checked the result as a whole: it does what was asked, runs, and the output is plausible
- [ ] **H1** I ran the tests or reproduced the key results myself, and read the important parts
- [ ] **H2** I read every changed line, understand it, and checked edge cases
- [ ] **H3** I validated it independently: new tests, a reference solution or method, or a second person's review
