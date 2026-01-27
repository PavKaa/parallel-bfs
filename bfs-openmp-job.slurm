#!/bin/bash
#SBATCH -J OpenMP_Job
#SBATCH -p cascade
#SBATCH -N 2
#SBATCH --ntasks=7
#SBATCH --cpus-per-task=48
#SBATCH -t 00:05:00

module purge

module load compiler/gcc/9 

export OMP_NUM_THREADS=$SLURM_CPUS_PER_TASK

echo "========================================="
echo "OpenMP Job Information"
echo "========================================="
echo "Number of threads: $OMP_NUM_THREADS"
echo "Node: $(hostname)"
echo "Start time: $(date)"
echo "========================================="

gcc -O2 -fopenmp bfs-openmp.c -o bfs-openmp

srun --exclusive -c 1 env OMP_NUM_THREADS=1 ./bfs-openmp &
srun --exclusive -c 2 env OMP_NUM_THREADS=2 ./bfs-openmp &
srun --exclusive -c 4 env OMP_NUM_THREADS=4 ./bfs-openmp &
srun --exclusive -c 8 env OMP_NUM_THREADS=8 ./bfs-openmp &
srun --exclusive -c 16 env OMP_NUM_THREADS=16 ./bfs-openmp &
srun --exclusive -c 32 env OMP_NUM_THREADS=32 ./bfs-openmp &
srun --exclusive -c 48 env OMP_NUM_THREADS=48 ./bfs-openmp &

wait

echo "========================================="
echo "End time: $(date)"
echo "========================================="