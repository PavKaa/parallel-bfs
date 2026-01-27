#!/bin/bash
#SBATCH -J MPI_Python_Job
#SBATCH -p tornado
#SBATCH -N 1
#SBATCH -t 00:05:00

module purge
module load python/3.12

echo "========================================="
echo "MPI Python Job Information"
echo "========================================="
echo "Node list: $SLURM_NODELIST"
echo "Start time: $(date)"
echo "========================================="

python -c "from mpi4py import MPI; print(MPI.Get_library_version())"

echo "========================================="
echo "End time: $(date)"
echo "========================================="