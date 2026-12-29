.section .text
.global task_entry

task_entry:
    jalr ra, s1, 0
    call task_exit
