#!/bin/bash
#SBATCH -J PTHREADS_Job
#SBATCH -p tornado
#SBATCH -N 1
#SBATCH -t 00:05:00
#SBATCH --output=bfs-pthreads-%j.out

module purge
module load compiler/gcc/9 

echo "========================================="
echo "PTHREADS Job Information"
echo "========================================="
echo "Node list: $SLURM_NODELIST"
echo "Start time: $(date)"
echo "========================================="

for NT in 1 2 4 8 16 32 48; do
    gcc -pthread -DTHREADS_NUMBER=$NT bfs-pthreads.c -o bfs-pthreads
    ./bfs-pthreads
done

wait

echo "========================================="
echo "End time: $(date)"
echo "========================================="