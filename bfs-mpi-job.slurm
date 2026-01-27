#!/bin/bash
#SBATCH -J MPI_Job
#SBATCH -p tornado
#SBATCH -N 1
#SBATCH -t 00:05:00

module purge
module load mpi/openmpi/4.1.6/gcc/11

echo "========================================="
echo "MPI Job Information"
echo "========================================="
echo "Node list: $SLURM_NODELIST"
echo "Start time: $(date)"
echo "========================================="

mpicc -O2 bfs-mpi.c -o bfs-mpi

mpiexec --mca pml ^ucx --mca btl ^openib -n 8 ./bfs-mpi

wait

echo "========================================="
echo "End time: $(date)"
echo "========================================="