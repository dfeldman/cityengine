/** Rules that go by the names of streets are words of one language, so they are parameters: a regular expression in the recipe, or nothing. */
export function named(rule: string): (name: string | undefined) => boolean {
  const re = rule ? new RegExp(rule) : null
  return (name) => re !== null && re.test(name ?? '')
}
