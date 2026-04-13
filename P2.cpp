#include <iostream>
#include <fstream>

using namespace std;

struct Header{
    int SLOTS = 0;
    int FREE_SLOTS_SPACE_PTR = 12;
    int FREE_RECORDS_SPACE_PTR = 8192;

    void print(){
        cout << "===[Headers]===" << endl;
        cout << "[Slots]: " << SLOTS << endl;
        cout << "[Posicion libre - Slots]: " << FREE_SLOTS_SPACE_PTR << endl;
        cout << "[Posicion libre - Registros]: " << FREE_RECORDS_SPACE_PTR << "\n" << endl;
    };
};

struct DirectorySlots {
    int OFFSET;
    int LENGTH;
    bool DELETED;

    DirectorySlots(
        int offset = 0,
        int length = 0,
        bool deleted = false
    ){
        this->OFFSET = offset;
        this->LENGTH = length;
        this->DELETED = deleted;
    }
};

struct MatriculaRecord{
    string CODIGO;
    int CICLO;
    float MENSUALIDAD;
    string OBSERVACIONES;

    MatriculaRecord(){
        this->CODIGO = "undefined";
        this->CICLO = 0;
        this->MENSUALIDAD = 0.0f;
        this->OBSERVACIONES = "undefined"; 
    };

    MatriculaRecord(
        string codigo, 
        int ciclo, 
        float mensualidad, 
        string observaciones){
        this->CODIGO = codigo;
        this->CICLO = ciclo;
        this->MENSUALIDAD = mensualidad;
        this->OBSERVACIONES = observaciones;
    };

    void print() const {
        cout << "===[Registro]===" << endl;
        cout << "[Codigo]: " << CODIGO << endl;
        cout << "[Ciclo]: " << CICLO << endl;
        cout << "[Mensualidad]: " << MENSUALIDAD << endl;
        cout << "[Observaciones]: " << OBSERVACIONES << "\n" << endl;
    };
};

struct SlotedPage {
    // Estructura del la pagina:
    // HEADER - siguiendo la idea de la clase, adiocion 1 puntero para insertar slots
    // DIRECTORY_SLOTS - las tuplas offset/legth se insertan independientes como records, pero estos crecen de arriba hacia abajo
    // FREE_SPACE - espacio libre entre los slots y records
    // RECORDS - crecen de abajo hacia arriba

    Header HEADER;
    string FILENAME;

    SlotedPage(string filename): FILENAME(filename){
        ifstream inFile(FILENAME, ios::binary);
        if(!inFile.is_open()) {
            ofstream create(FILENAME, ios::binary);
            create.close();
        } else {
            inFile.read((char*)&HEADER, sizeof(HEADER));
            inFile.close();
        }
    };

    MatriculaRecord* load(){
        cout << "Recuperando todos los registros..." << endl;
        MatriculaRecord* records = new MatriculaRecord[HEADER.SLOTS];
        ifstream inAllFiles(FILENAME, ios::binary);
        if(!inAllFiles.is_open()) return records;

        for(int i=0; i<HEADER.SLOTS; i++){
            int slot_ptr = sizeof(Header) + (i)*(sizeof(DirectorySlots));
            DirectorySlots read_slot;
            inAllFiles.seekg(slot_ptr, ifstream::beg);
            inAllFiles.read((char*)&read_slot, sizeof(DirectorySlots));
            if(read_slot.DELETED == true) continue;
            
            MatriculaRecord record;
            size_t size_codigo;
            inAllFiles.seekg(read_slot.OFFSET, ifstream::beg);
            inAllFiles.read((char*)&size_codigo, sizeof(size_codigo));
            record.CODIGO.resize(size_codigo);
            inAllFiles.read(&record.CODIGO[0], size_codigo);

            inAllFiles.read((char*)&record.CICLO, sizeof(record.CICLO));

            inAllFiles.read((char*)&record.MENSUALIDAD, sizeof(record.MENSUALIDAD));

            size_t size_observaciones;
            inAllFiles.read((char*)&size_observaciones, sizeof(size_observaciones));
            record.OBSERVACIONES.resize(size_observaciones);
            inAllFiles.read(&record.OBSERVACIONES[0], size_observaciones);

            records[i] = record;
        }

        inAllFiles.close();
        return records;
    };

    void add(const MatriculaRecord& record){
        cout << "Guardando registro...\n" << endl;
        record.print();

        fstream outFile(FILENAME, ios::in | ios::out | ios::binary);
        if (!outFile.is_open()) return;
        int record_size = (int)(
            (sizeof(size_t) + record.CODIGO.size()) +
            (sizeof(record.CICLO)) +
            (sizeof(record.MENSUALIDAD)) +
            (sizeof(size_t) + record.OBSERVACIONES.size())
        );
        int new_n_slots = HEADER.SLOTS + 1;
        int new_free_slots_space_ptr = HEADER.FREE_SLOTS_SPACE_PTR + sizeof(DirectorySlots);
        int new_free_records_space_ptr = HEADER.FREE_RECORDS_SPACE_PTR - record_size;
        if (new_free_slots_space_ptr >= new_free_records_space_ptr) return;
 
        // HEADERS
        outFile.write((char*)&new_n_slots, sizeof(new_n_slots));
        outFile.write((char*)&new_free_slots_space_ptr, sizeof(new_free_slots_space_ptr));
        outFile.write((char*)&new_free_records_space_ptr, sizeof(new_free_records_space_ptr));

        // SLOTS
        outFile.seekp(HEADER.FREE_SLOTS_SPACE_PTR, ifstream::beg);
        DirectorySlots new_slot = {new_free_records_space_ptr, record_size};
        outFile.write((char*)&new_slot, sizeof(DirectorySlots));
        HEADER.SLOTS = new_n_slots;
        HEADER.FREE_SLOTS_SPACE_PTR = new_free_slots_space_ptr;

        // El tema con los atributos varaibles, es que aunque posea el length
        // del record completo, aun necesito saber las logitudes/tamaños independientes
        // de los atributos propiamente variable, por lo que opté por convencionalmente
        // guardar la data de los aitrbutos variables con strings contiguos al tamaño
        // del atributo variable como: [size][ch1][ch2][...][chn]

        // RECORDS
        outFile.seekp(new_free_records_space_ptr, ifstream::beg);
        
        // CODIGO
        size_t size_codigo = record.CODIGO.length();
        outFile.write((char*)&size_codigo, sizeof(size_codigo));
        outFile.write(record.CODIGO.data(), size_codigo);

        // CICLO
        outFile.write((char*)&record.CICLO, sizeof(record.CICLO));
        
        // MENSUALIDAD
        outFile.write((char*)&record.MENSUALIDAD, sizeof(record.MENSUALIDAD));

        // OBSERVACIONES
        size_t size_observaciones = record.OBSERVACIONES.length();
        outFile.write((char*)&size_observaciones, sizeof(size_observaciones));
        outFile.write(record.OBSERVACIONES.data(), size_observaciones);
        HEADER.FREE_RECORDS_SPACE_PTR = new_free_records_space_ptr;

        outFile.close();
    };

    MatriculaRecord readRecord(int pos){
        cout << "Cargando registro...\n" << endl;

        MatriculaRecord record;
        int total_slots = (HEADER.FREE_SLOTS_SPACE_PTR - 12) / sizeof(DirectorySlots);
        if(total_slots < pos) return record;

        ifstream inFile(FILENAME, ios::binary);
        if(!inFile.is_open()) return record;

        // SLOT
        DirectorySlots read_slot;
        int slot_ptr = sizeof(Header) + (pos - 1)*(sizeof(DirectorySlots));
        inFile.seekg(slot_ptr, ifstream::beg);
        inFile.read((char*)&read_slot, sizeof(DirectorySlots));
        if(read_slot.DELETED == true) return record;

        // Siguiendo la convencion de la escritura, los atributos variables del
        // record se leen primera recapturando el tamaño total del string, redimensionando
        // el tamaño actual del atributo y finalmente copiando los caracteres al string
        inFile.seekg(read_slot.OFFSET, ifstream::beg);

        // CODIGO
        size_t size_codigo;
        inFile.read((char*)&size_codigo, sizeof(size_codigo));
        record.CODIGO.resize(size_codigo);
        inFile.read(&record.CODIGO[0], size_codigo);

        // CICLO
        inFile.read((char*)&record.CICLO, sizeof(record.CICLO));

        // MENSUALIDAD
        inFile.read((char*)&record.MENSUALIDAD, sizeof(record.MENSUALIDAD));

        // OBSERVACIONES
        size_t size_observaciones;
        inFile.read((char*)&size_observaciones, sizeof(size_observaciones));
        record.OBSERVACIONES.resize(size_observaciones);
        inFile.read(&record.OBSERVACIONES[0], size_observaciones);

        inFile.close();
        return record;
    };
    
    void remove(int pos){
        cout << "Marcando registro...\n" << endl;

        MatriculaRecord record;
        if(HEADER.SLOTS < pos) return;

        fstream deleteFile(FILENAME, ios::in | ios::out | ios::binary);
        if(!deleteFile.is_open()) return;

        // El metodo remove se encarga de la eliminacion logica de los recods,
        // esencialmente solo se marcan como eliminado los slots, de modo que en 
        // tiempo de ejecucion se retorne un registro no definido
        DirectorySlots read_slot;
        int slot_ptr = sizeof(Header) + (pos - 1)*(sizeof(DirectorySlots));
        deleteFile.seekg(slot_ptr, ifstream::beg);
        deleteFile.read((char*)&read_slot, sizeof(DirectorySlots));
  
        deleteFile.seekp(slot_ptr, ifstream::beg);
        read_slot.DELETED = true;
        deleteFile.write((char*)&read_slot, sizeof(DirectorySlots));

        HEADER.SLOTS--;
        deleteFile.seekp(0, ifstream::beg);
        deleteFile.write((char*)&HEADER, sizeof(HEADER));
        
        deleteFile.close();
    };

    void compact() {
        cout << "Compactando registros...\n" << endl;
        fstream compactFile(FILENAME, ios::in | ios::out | ios::binary);
        if(!compactFile.is_open()) return;

        int total_slots = (HEADER.FREE_SLOTS_SPACE_PTR - 12) / sizeof(DirectorySlots);

        // El metodo compact es la elimancion fisica de los slots, la idea general es
        // reconstruir la página de records sobreescibiendo aquellos slots y registros 
        // que no han sido marcado como eliminados, me apoyo del LENGTH para evitar deserilizar
        // por campo y solo mover como unidad completa el record

        // Pasada 1: leer todos los slots y los bytes crudos de los válidos
        DirectorySlots* slots = new DirectorySlots[total_slots];
        char** raw_records = new char*[total_slots];
        int valid_count = 0;

        compactFile.seekg(12, ifstream::beg);
        for(int i = 0; i < total_slots; i++){
            compactFile.read((char*)&slots[i], sizeof(DirectorySlots));
            if(slots[i].DELETED){
                raw_records[i] = nullptr;
                continue;
            }
            raw_records[i] = new char[slots[i].LENGTH];
            compactFile.seekg(slots[i].OFFSET, ifstream::beg);
            compactFile.read(raw_records[i], slots[i].LENGTH);
            compactFile.seekg(12 + (i + 1) * sizeof(DirectorySlots), ifstream::beg);
            valid_count++;
        }

        // Pasada 2: reescribir slots y bytes crudos
        int new_free_slots_ptr = 12;
        int new_free_records_ptr = 8192;
        for(int i = 0; i < total_slots; i++){
            if(slots[i].DELETED) continue;
            new_free_records_ptr -= slots[i].LENGTH;
            DirectorySlots new_slot(new_free_records_ptr, slots[i].LENGTH);
            compactFile.seekp(new_free_slots_ptr, ifstream::beg);
            compactFile.write((char*)&new_slot, sizeof(DirectorySlots));
            new_free_slots_ptr += sizeof(DirectorySlots);
            compactFile.seekp(new_free_records_ptr, ifstream::beg);
            compactFile.write(raw_records[i], slots[i].LENGTH);
        }

        HEADER.FREE_SLOTS_SPACE_PTR = new_free_slots_ptr;
        HEADER.FREE_RECORDS_SPACE_PTR = new_free_records_ptr;
        compactFile.seekp(0, ifstream::beg);
        compactFile.write((char*)&HEADER, sizeof(HEADER));

        for(int i = 0; i < total_slots; i++) if(raw_records[i]) delete[] raw_records[i];
        delete[] raw_records;
        delete[] slots;
        compactFile.close();
        HEADER.print();
    }
};

void insertRandomRecords(SlotedPage& slt_page, int n_records){
    for (int i = 0; i < n_records; i++){
        MatriculaRecord record(
            // utec existe desde el 2011
            to_string(rand() % (202600000 - 201100000 + 1) + 201100000), 
            rand() % (2026 - 2011 + 1) + 2011,
            // tomando en cuenta las escalas A=1080, E=570 y 20 creditos promedio
            (rand() % (21600 - 11400 + 1) + 11400) + (rand() % (100 + 1)) / 100.0f, 
            "Registro numero " + to_string(i + 1)
        );
        slt_page.add(record);
        slt_page.HEADER.print();
    };
}


int main(){
    srand(time(NULL));

    int opcion;
    SlotedPage slt_page("matricula.bin");
    MatriculaRecord record; 
    MatriculaRecord* records; 

    while(true){
        cout << "===[Sloted Pages]===" << endl;
        cout << "1: Insertar N registros " << endl;
        cout << "2: Consultar registro x posicion" << endl;
        cout << "3: Recuperar todos los registros" << endl;
        cout << "4: Eliminar un registro" << endl;
        cout << "5: Salir" << endl;
        cout << "Opcion: ";
        cin >> opcion;
        cout << endl;

        slt_page.HEADER.print();
        
        if(opcion==1){
            int n;
            cout << "Ingrese el numero de registros a insertar: ";
            cin >> n;
            insertRandomRecords(slt_page, n);
            continue;
        }
        else if (opcion==2){
            int pos_add;
            cout << "Ingrese la posicion del registro a consultar: ";
            cin >> pos_add;
            record = slt_page.readRecord(pos_add);
            record.print();
            continue;
        }
        else if (opcion==3){
            records = slt_page.load();
            for(int i=0; i<slt_page.HEADER.SLOTS; i++) records[i].print();
            continue;
        }
        else if (opcion==4){
            int pos_remove;
            cout << "Ingrese la posicion del registro a eliminar: ";
            cin >> pos_remove;
            slt_page.remove(pos_remove);
            continue;
        }
        else break;
    }

    slt_page.compact();
    return 0;   
}