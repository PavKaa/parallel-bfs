import networkx as nx
import matplotlib.pyplot as plt


graph = nx.Graph()

with open('graph.txt', 'r', encoding='utf-8') as file:
    size = int(file.readline())

    for i in range(size):
        graph.add_node(i)

    for i in range(size):
        edges = [(i, int(vertex)) for vertex in file.readline().strip().split(' ')]
        graph.add_edges_from(edges)

print(graph)

pos = nx.circular_layout(graph)
nx.draw(graph, with_labels = True)

plt.show()
