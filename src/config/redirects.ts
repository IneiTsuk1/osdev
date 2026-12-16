/**
 * Build steps that were merged into another page (v0.15.0). Old links and
 * bookmarks land on the new page, at the section that holds the old step.
 */
export const movedBuildSteps: Record<string, string> = {
  'print-to-serial': 'print-to-serial-and-screen',
  'draw-text-on-screen': 'print-to-serial-and-screen#draw-text-on-the-screen',
  'load-your-own-gdt': 'set-up-the-gdt-and-catch-exceptions',
  'catch-cpu-exceptions': 'set-up-the-gdt-and-catch-exceptions#catch-cpu-exceptions',
  'read-the-memory-map': 'find-and-allocate-physical-memory',
  'allocate-physical-frames': 'find-and-allocate-physical-memory#allocate-physical-frames',
  'handle-hardware-interrupts': 'handle-interrupts-and-count-time',
  'count-time-with-a-timer': 'handle-interrupts-and-count-time#count-time-with-a-timer',
  'create-kernel-threads': 'create-and-schedule-kernel-threads',
  'schedule-threads-with-the-timer': 'create-and-schedule-kernel-threads#schedule-threads-with-the-timer',
  'run-code-in-user-mode': 'enter-user-mode-and-add-system-calls',
  'add-system-calls': 'enter-user-mode-and-add-system-calls#add-system-calls',
  'give-each-cpu-its-own-data': 'wake-the-other-cpus#give-each-cpu-its-own-data',
  'put-guard-pages-under-kernel-stacks': 'guard-kernel-stacks',
  'catch-stack-smashing-with-canaries': 'guard-kernel-stacks#catch-stack-smashing-with-canaries',
  'send-interrupts-as-messages-with-msi': 'send-interrupts-as-messages',
  'give-each-queue-its-own-interrupt': 'send-interrupts-as-messages#give-each-queue-its-own-interrupt',
}
