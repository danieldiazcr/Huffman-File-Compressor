/*
    Huffman File Compressor

    Proyecto en C++ que implementa compresión y descompresión
    de archivos utilizando el algoritmo Huffman.

    Incluye:
    - Árboles Huffman
    - Min Heap
    - Manejo de archivos binarios
    - Codificación bit a bit
*/
#include <iostream>
#include <fstream>
#include <vector>
#include <string>
#include <ctime>
#include <cstdlib>

using namespace std;

#define Char_size 256 // Define el tamaño de la tabla de caracteres

//Estructura del nodo para la codificación Huffman
struct NodeEncode {
    unsigned char character; // Caracter almacenado en el nodo
    long long int Freq; // Frecuencia del caracter
    NodeEncode* left; // Puntero al hijo izquierdo
    NodeEncode* right; // Puntero al hijo derecho

    //Constructor del nodo
    NodeEncode(unsigned char c, long long int f, NodeEncode* l = NULL, NodeEncode* r = NULL)
        : character(c), Freq(f), left(l), right(r) {}
};

//Estructura del nodo para la decodificación Huffman
struct NodeDecode {
    unsigned char character; // Caracter almacenado en el nodo
    NodeDecode* left; // Puntero al hijo izquierdo
    NodeDecode* right; // Puntero al hijo derecho

    //Constructor del nodo
    NodeDecode(char c, NodeDecode* l = NULL, NodeDecode* r = NULL)
        : character(c), left(l), right(r) {}
};

//Función para crear el árbol Huffman desde el archivo de entrada
NodeDecode* Make_Huffman_tree(ifstream& input) {
    char ch;
    input.get(ch); // Lee el siguiente caracter del archivo
    if (ch == '1') {
        input.get(ch); // Si es '1', lee el siguiente caracter que representa el nodo
        return new NodeDecode(ch); // Crea un nodo con el caracter
    }
    else {
        NodeDecode* left = Make_Huffman_tree(input); // Recursivamente crea el subárbol izquierdo
        NodeDecode* right = Make_Huffman_tree(input); // Recursivamente crea el subárbol derecho
        return new NodeDecode(-1, left, right); // Crea un nodo interno con los subárboles
    }
}

//Función para decodificar el archivo comprimido
void decode(ifstream& input, string filename, NodeDecode* Root, long long int Total_Freq) {
    ofstream output((filename.erase(filename.size() - 4)).c_str(), ios::binary); // Abre el archivo de salida para escritura binaria
    if (!output.good()) { // Verifica si la apertura del archivo fue exitosa
        perror("Error:\t"); // Muestra un mensaje de error
        exit(-1); // Sale del programa con un código de error
    }
    bool eof_flag = false; // Bandera para indicar el final del archivo
    char bits_8; // Variable para almacenar los bits del archivo
    NodeDecode* pointer = Root; // Puntero para recorrer el árbol Huffman
    while (input.get(bits_8)) { // Lee un byte del archivo comprimido
        int counter = 7; // Inicializa el contador de bits en el byte
        while (counter >= 0) { // Itera sobre los bits del byte
            if (!pointer->left && !pointer->right) { // Si es una hoja del árbol Huffman
                output << pointer->character; // Escribe el caracter en el archivo de salida
                Total_Freq--; // Reduce la frecuencia total de caracteres
                if (!Total_Freq) { // Si se alcanza el final del archivo
                    eof_flag = true; // Establece la bandera de final de archivo
                    break; // Sale del bucle interno
                }
                pointer = Root; // Reinicia el puntero al nodo raíz
                continue; // Continúa con el siguiente bit
            }
            if ((bits_8 & (1 << counter))) { // Si el bit es 1
                pointer = pointer->right; // Se mueve al hijo derecho
                counter--; // Reduce el contador de bits
            }
            else { // Si el bit es 0
                pointer = pointer->left; // Se mueve al hijo izquierdo
                counter--; // Reduce el contador de bits
            }
        }
        if (eof_flag) // Si se alcanzó el final del archivo
            break; // Sale del bucle externo
    }
    output.close(); // Cierra el archivo de salida
}
//Función para ajustar el heap mínimo hacia abajo
void Mindownheap(vector<NodeEncode*>& A, int i, int length) {
    int least = i; // Inicializa el índice del elemento más pequeño como el índice actual
    if (2 * i + 1 <= length && A[2 * i + 1]->Freq < A[i]->Freq) { // Si el hijo izquierdo existe y su frecuencia es menor que la del nodo actual
        least = 2 * i + 1; // Actualiza el índice del elemento más pequeño
        if (2 * i + 2 <= length && A[2 * i + 2]->Freq < A[2 * i + 1]->Freq) // Si el hijo derecho existe y su frecuencia es menor que la del hijo izquierdo
            least = 2 * i + 2; // Actualiza el índice del elemento más pequeño
    }
    else if (2 * i + 2 <= length && A[2 * i + 2]->Freq < A[i]->Freq) // Si solo el hijo derecho existe y su frecuencia es menor que la del nodo actual
        least = 2 * i + 2; // Actualiza el índice del elemento más pequeño
    if (least != i) { // Si el índice del elemento más pequeño es diferente del índice actual
        swap(A[i], A[least]); // Intercambia los elementos en los índices
        Mindownheap(A, least, length); // Llama recursivamente para ajustar el subárbol
    }
}


//Función para extraer el nodo mínimo del heap
NodeEncode* Extract_min(vector<NodeEncode*>& A) {
    if (A.size() < 1) // Si el heap está vacío
        return NULL; // Retorna nulo
    NodeEncode* minimum = A[0]; // Obtiene el elemento mínimo que está en la raíz
    A[0] = A.back(); // Reemplaza la raíz con el último elemento
    A.pop_back(); // Elimina el último elemento (el mínimo)
    Mindownheap(A, 0, A.size() - 1); // Ajusta el heap para mantener la propiedad de mínimos
    return minimum; // Retorna el elemento mínimo extraído
}

//Función para insertar un nodo en el heap mínimo
void Insert_MinHeap(vector<NodeEncode*>& A, NodeEncode* element) {
    A.push_back(element); // Agrega el nuevo elemento al final del vector
    int i = A.size() - 1; // Obtiene el índice del nuevo elemento
    while (i > 0 && A[(i - 1) / 2]->Freq > A[i]->Freq) { // Mientras el índice no sea la raíz y el padre tenga una frecuencia mayor que el elemento actual
        swap(A[i], A[(i - 1) / 2]); // Intercambia el elemento con su padre
        i = (i - 1) / 2; // Actualiza el índice al del padre
    }
}


//Función para construir el heap mínimo
void Build_Minheap(vector<NodeEncode*>& A, int length) {
    for (int i = (length - 1) / 2; i >= 0; i--) { // Comienza desde el último nodo no hoja
        Mindownheap(A, i, length); // Ajusta el subárbol con raíz en el nodo i
    }
}

//Función para almacenar los códigos Huffman
void store_codes(NodeEncode* Root, char single_code[], int index, vector<long long int>& Huffman_codemap) {
    if (Root->left) { // Si existe un hijo izquierdo
        single_code[index] = '0'; // Asigna '0' al código Huffman del hijo izquierdo
        store_codes(Root->left, single_code, index + 1, Huffman_codemap); // Llama recursivamente para el hijo izquierdo
    }
    if (Root->right) { // Si existe un hijo derecho
        single_code[index] = '1'; // Asigna '1' al código Huffman del hijo derecho
        store_codes(Root->right, single_code, index + 1, Huffman_codemap); // Llama recursivamente para el hijo derecho
    }
    if (!Root->left && !Root->right) { // Si es una hoja del árbol Huffman
        for (int i = index; i >= 0; i--) { // Recorre el código Huffman generado
            if (i != index) { // Si no es el primer bit del código Huffman
                Huffman_codemap[Root->character] *= 10; // Multiplica el código Huffman por 10 para añadir un nuevo bit
                Huffman_codemap[Root->character] += single_code[i] - '0'; // Agrega el nuevo bit al código Huffman
            }
            else
                Huffman_codemap[Root->character] = 1; // Si es el primer bit del código Huffman, establece el código Huffman como 1
        }
    }
}
//Función para almacenar el árbol Huffman en el archivo de salida
void store_tree(ofstream& input, NodeEncode* Root) {
    if (!Root->left && !Root->right) { // Si es una hoja del árbol Huffman
        input << '1'; // Escribe '1' en el archivo para indicar un nodo hoja
        input << Root->character; // Escribe el caracter en el archivo
    }
    else { // Si es un nodo interno
        input << '0'; // Escribe '0' en el archivo para indicar un nodo interno
        store_tree(input, Root->left); // Llama recursivamente para el hijo izquierdo
        store_tree(input, Root->right); // Llama recursivamente para el hijo derecho
    }
}

//Función para construir el árbol Huffman
NodeEncode* Huffman(long long int Count[]) {
    vector<NodeEncode*> minheap; // Vector para almacenar el heap mínimo
    for (int i = 0; i < Char_size; i++) // Itera sobre todos los caracteres posibles
        if (Count[i] != 0) // Si el caracter tiene una frecuencia mayor que cero
            minheap.push_back(new NodeEncode(i, Count[i])); // Agrega un nodo al heap con el caracter y su frecuencia
    Build_Minheap(minheap, minheap.size() - 1); // Construye el heap mínimo a partir de los nodos creados

    // Mientras haya más de un nodo en el heap
    while (minheap.size() != 1) {
        // Extrae los dos nodos de menor frecuencia del heap y crea un nuevo nodo con ellos
        NodeEncode* Z = new NodeEncode(-1, 0, Extract_min(minheap), Extract_min(minheap));
        Z->Freq = Z->left->Freq + Z->right->Freq; // Calcula la frecuencia del nuevo nodo como la suma de las frecuencias de los nodos extraídos
        Insert_MinHeap(minheap, Z); // Inserta el nuevo nodo en el heap
    }
    return minheap[0]; // Retorna la raíz del árbol Huffman, que es el único nodo restante en el heap
}

//Función para escribir el archivo comprimido
void Write_compressed(ifstream& input, ofstream& output, vector<long long int>& Huffman_codemap) {
    char ch;
    unsigned char bits_8 = 0; // Representa un byte de 8 bits
    long long int counter = 0; // Contador de bits en el byte
    while (input.get(ch)) {
        long long int temp = Huffman_codemap[static_cast<unsigned char>(ch)]; // Obtiene el código Huffman del caracter actual
        while (temp != 1) {
            bits_8 <<= 1; // Desplaza los bits hacia la izquierda para añadir uno nuevo
            if ((temp % 10) != 0) // Si el último dígito del código Huffman es 1
                bits_8 |= 1; // Establece el último bit del byte como 1
            temp /= 10; // Divide el código Huffman por 10 para eliminar el último dígito
            counter++; // Incrementa el contador de bits
            if (counter == 8) { // Si se ha llenado el byte
                output << bits_8; // Escribe el byte en el archivo de salida
                counter = bits_8 = 0; // Reinicia el contador y el byte
            }
        }
    }
    while (counter != 8) { // Si quedan bits en el último byte
        bits_8 <<= 1; // Desplaza los bits hacia la izquierda para añadir ceros
        counter++; // Incrementa el contador de bits
    }
    output << bits_8; // Escribe el último byte en el archivo de salida
    output.close(); // Cierra el archivo de salida
}

//Función para reiniciar los contadores
void reset_counters(long long int Count[], vector<long long int>& Huffman_codemap) {
    for (int i = 0; i < Char_size; i++) {
        Count[i] = 0; // Reinicia el contador de frecuencia para cada caracter
        Huffman_codemap[i] = 0; // Reinicia el mapa de códigos Huffman
    }
}
//Función principal del programa
int main(int argc, char* argv[]) {
    vector<long long int> Huffman_codemap(Char_size); // Vector para almacenar los códigos Huffman
    long long int Count[Char_size] = { 0 }; // Arreglo para almacenar las frecuencias de caracteres
    int opt; // Variable para almacenar la opción seleccionada por el usuario

    // Bucle principal del programa
    while (true) {
        system("CLS"); // Limpia la pantalla de la consola
        cout << "\n-------------------------------- Compresor y Descompresor de Archivos -------------------------------- \n\n";
        cout << "1. Comprimir\n";
        cout << "2. Descomprimir\n";
        cout << "3. Salir\n\n";
        cout << "Digite la Opcion: ";
        cin >> opt; // Lee la opción seleccionada por el usuario
        cout << endl;

        switch (opt) {
        case 1: { // Opción para comprimir archivos
            string filename2; // Variable para almacenar el nombre del archivo a comprimir
            cout << "--------------------------------- Compresor de Archivos --------------------------------- \n";
            cout << "Digite el nombre del archivo a comprimir + extension: ";
            cin >> filename2; // Lee el nombre del archivo a comprimir
            string full_path = filename2;
            ifstream input_file2(full_path.c_str(), ios::binary); // Abre el archivo de entrada en modo binario
            if (!input_file2.good()) { // Verifica si se pudo abrir el archivo de entrada correctamente
                perror("Error:\t"); // Muestra un mensaje de error
                system("pause"); // Pausa la ejecución del programa
                break; // Sale del caso switch
            }
            cout << "\nComprimiendo el archivo.....";
            clock_t start_time2 = clock(); // Inicia el conteo del tiempo de ejecución
            char ch2;
            while (input_file2.get(ch2)) // Lee el archivo de entrada byte por byte y actualiza las frecuencias de caracteres
                Count[static_cast<unsigned char>(ch2)]++;
            input_file2.clear(); // Limpia el estado del archivo de entrada
            input_file2.seekg(0); // Vuelve al principio del archivo de entrada
            NodeEncode* tree = Huffman(Count); // Construye el árbol Huffman a partir de las frecuencias de caracteres
            ofstream output_file((full_path + ".cmp").c_str(), ios::binary); // Abre el archivo de salida en modo binario
            if (!output_file.good()) { // Verifica si se pudo abrir el archivo de salida correctamente
                perror("Error: "); // Muestra un mensaje de error
                system("pause"); // Pausa la ejecución del programa
                break; // Sale del caso switch
            }
            output_file << tree->Freq; // Escribe la frecuencia total en el archivo de salida
            output_file << ','; // Escribe una coma como delimitador
            store_tree(output_file, tree); // Almacena el árbol Huffman en el archivo de salida
            output_file << ' '; // Escribe un espacio en blanco
            char single_code[16]; // Arreglo para almacenar los códigos Huffman de un solo caracter
            store_codes(tree, single_code, 0, Huffman_codemap); // Almacena los códigos Huffman en el mapa correspondiente
            Write_compressed(input_file2, output_file, Huffman_codemap); // Escribe el archivo comprimido
            input_file2.close(); // Cierra el archivo de entrada
            output_file.close(); // Cierra el archivo de salida
            clock_t stop_time2 = clock(); // Detiene el conteo del tiempo de ejecución
            reset_counters(Count, Huffman_codemap); // Reinicia los contadores de frecuencia y el mapa de códigos Huffman
            if (remove(full_path.c_str()) != 0) // Elimina el archivo original después de la compresión
                perror("Error deleting the original file:  "); // Muestra un mensaje de error si no se puede eliminar el archivo original
            cout << "\n\n********************************************* Archivo comprimido *********************************************\n\n";
            cout << "Tiempo necesario para comprimir: " << double(stop_time2 - start_time2) / CLOCKS_PER_SEC << " segundos\n\n"; // Muestra el tiempo necesario para comprimir el archivo
            system("pause"); // Pausa la ejecución del programa
            break; // Sale del caso switch
        }
        case 2: { // Opción para descomprimir archivos
            string filename1; // Variable para almacenar el nombre del archivo a descomprimir
            cout << "--------------------------------- Descompresor de Archivos --------------------------------- \n";
            cout << "Digite el nombre del archivo a descomprimir + extension: ";
            cin >> filename1; // Lee el nombre del archivo a descomprimir
            string full_path = filename1;
            ifstream input_file1(full_path.c_str(), ios::binary); // Abre el archivo de entrada en modo binario
            if (!input_file1.good()) { // Verifica si se pudo abrir el archivo de entrada correctamente
                perror("Error:\t"); // Muestra un mensaje de error
                system("pause"); // Pausa la ejecución del programa
                break; // Sale del caso switch
            }
            if (filename1.find(".cmp") == string::npos) { // Verifica si el archivo ya está descomprimido
                cout << "Error: File is already decompressed\n\n"; // Muestra un mensaje de error
                system("pause"); // Pausa la ejecución del programa
                break; // Sale del caso switch
            }
            cout << "\nDescomprimiendo el archivo...."; // Mensaje indicando que se está descomprimiendo el archivo
            clock_t start_time1 = clock(); // Inicia el conteo del tiempo de ejecución
            long long int Total_freq = 0; // Variable para almacenar la frecuencia total de caracteres
            char ch1; // Variable para leer los caracteres del archivo comprimido
            while (input_file1.get(ch1)) { // Lee el archivo de entrada hasta encontrar la coma que indica el final de la frecuencia total
                if (ch1 == ',')
                    break;
                Total_freq *= 10; // Actualiza la frecuencia total
                Total_freq += ch1 - '0'; // Actualiza la frecuencia total
            }
            NodeDecode* Huffman_tree = Make_Huffman_tree(input_file1); // Construye el árbol Huffman a partir del archivo comprimido
            input_file1.get(ch1); // Lee el siguiente carácter después de la coma
            decode(input_file1, full_path, Huffman_tree, Total_freq); // Decodifica el archivo comprimido
            input_file1.close(); // Cierra el archivo de entrada
            clock_t stop_time1 = clock(); // Detiene el conteo del tiempo de ejecución
            if (remove(full_path.c_str()) != 0) // Elimina el archivo comprimido después de la descompresión
                perror("Error deleting the compressed file: "); // Muestra un mensaje de error si no se puede eliminar el archivo comprimido
            cout << "\n\n******************************************* Archivo descomprimido *******************************************\n\n"; // Mensaje indicando que se ha descomprimido el archivo
            cout << "Tiempo necesario para descomprimir: " << double(stop_time1 - start_time1) / CLOCKS_PER_SEC << " segundos\n\n"; // Muestra el tiempo necesario para descomprimir el archivo
            system("pause"); // Pausa la ejecución del programa
            break; // Sale del caso switch
        }
        case 3:
            exit(0); // Termina la ejecución del programa
        default:
            cout << "Opcion invalida. Por favor, ingrese una opcion valida." << endl;
        }

        cout << endl;
    }
    system("pause");
    return 0; // Retorna 0 para indicar una salida exitosa del programa
}

//Corridas

/*
-------------------------------- Compresor y Descompresor de Archivos --------------------------------

1. Comprimir
2. Descomprimir
3. Salir

Digite la Opcion: 1

--------------------------------- Compresor de Archivos ---------------------------------
Digite el nombre del archivo a comprimir: PADRON_COMPLETO.txt

Comprimiendo el archivo.....

********************************************* Archivo comprimido *********************************************

Tiempo necesario para comprimir: 72.592 segundos

Presione una tecla para continuar . . .
*/

/*
-------------------------------- Compresor y Descompresor de Archivos --------------------------------

1. Comprimir
2. Descomprimir
3. Salir

Digite la Opcion: 2

--------------------------------- Descompresor de Archivos ---------------------------------
Digite el nombre del archivo a descomprimir: PADRON_COMPLETO.txt.cmp

Descomprimiendo el archivo....

******************************************* Archivo descomprimido *******************************************

Tiempo necesario para descomprimir: 55.647 segundos

Presione una tecla para continuar . . .
*/